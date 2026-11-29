#pragma once
#include <cmath>
#include <ctime>

namespace SolarCore {

struct SolarTimes {
  int sunriseMinutes; // 0..1439 local minute of the day
  int sunsetMinutes;  // 0..1439 local minute of the day
  bool valid;
};

// Calculate timezone offset in seconds between local time and GMT
inline int getTzOffsetSec(const struct tm& local, const struct tm& gmt) {
  int diff = (local.tm_hour - gmt.tm_hour) * 3600 + (local.tm_min - gmt.tm_min) * 60;
  if (local.tm_year > gmt.tm_year || (local.tm_year == gmt.tm_year && local.tm_yday > gmt.tm_yday)) {
    diff += 86400;
  } else if (local.tm_year < gmt.tm_year || (local.tm_year == gmt.tm_year && local.tm_yday < gmt.tm_yday)) {
    diff -= 86400;
  }
  return diff;
}

// Calculate Sunrise and Sunset in local minutes from midnight using NOAA algorithm
inline SolarTimes calculate(double lat, double lng, const struct tm& local, const struct tm& gmt) {
  SolarTimes res = { 420, 1080, false }; // Default fallback 07:00, 18:00
  if (lat < -90.0 || lat > 90.0 || lng < -180.0 || lng > 180.0) return res;

  int N = local.tm_yday + 1;
  double lngHour = lng / 15.0;

  double t_rise = N + ((6.0 - lngHour) / 24.0);
  double t_set = N + ((18.0 - lngHour) / 24.0);

  auto compute = [&](double t, bool isSunrise) -> double {
    double M = (0.9856 * t) - 3.289;
    double radM = M * (M_PI / 180.0);
    double L = M + (1.916 * std::sin(radM)) + (0.020 * std::sin(2.0 * radM)) + 282.634;
    L = std::fmod(L, 360.0);
    if (L < 0.0) L += 360.0;

    double radL = L * (M_PI / 180.0);
    double RA = std::atan(0.91764 * std::tan(radL)) * (180.0 / M_PI);
    RA = std::fmod(RA, 360.0);
    if (RA < 0.0) RA += 360.0;

    double Lquadrant = std::floor(L / 90.0) * 90.0;
    double RAquadrant = std::floor(RA / 90.0) * 90.0;
    RA += (Lquadrant - RAquadrant);
    RA /= 15.0;

    double sinDec = 0.39782 * std::sin(radL);
    double cosDec = std::cos(std::asin(sinDec));

    double radLat = lat * (M_PI / 180.0);
    double zenith = 90.83333333333333; // official zenith for sunrise/sunset
    double radZenith = zenith * (M_PI / 180.0);

    double cosH = (std::cos(radZenith) - (sinDec * std::sin(radLat))) / (cosDec * std::cos(radLat));
    if (cosH > 1.0 || cosH < -1.0) return -1.0; // Polar day or night

    double H = isSunrise ? (360.0 - (std::acos(cosH) * (180.0 / M_PI))) : (std::acos(cosH) * (180.0 / M_PI));
    H /= 15.0;

    double T = H + RA - (0.06571 * t) - 6.622;
    double UT = std::fmod(T - lngHour, 24.0);
    if (UT < 0.0) UT += 24.0;
    return UT;
  };

  double utRise = compute(t_rise, true);
  double utSet = compute(t_set, false);
  if (utRise < 0.0 || utSet < 0.0) return res;

  double tzOffsetHours = getTzOffsetSec(local, gmt) / 3600.0;

  double locRise = std::fmod(utRise + tzOffsetHours, 24.0);
  if (locRise < 0.0) locRise += 24.0;

  double locSet = std::fmod(utSet + tzOffsetHours, 24.0);
  if (locSet < 0.0) locSet += 24.0;

  res.sunriseMinutes = (int)std::round(locRise * 60.0);
  res.sunsetMinutes = (int)std::round(locSet * 60.0);
  res.valid = true;
  return res;
}

} // namespace SolarCore
