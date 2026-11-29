#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace TextCore {
constexpr size_t MAX_TEXT = 160;
constexpr size_t MAX_COLUMNS = MAX_TEXT * 9; // eight glyph columns plus one space
inline bool validText(const char* text, size_t length) {
 if (!length || length > MAX_TEXT) return false;
 bool visible = false;
 for (size_t i=0;i<length;++i) {
  const unsigned char c=text[i];
  if (c<32 || c>126) return false;
  if (c!=' ') visible=true;
 }
 return visible;
}
inline bool weekdayWindow(bool timeValid,int weekday,int minute,int start,int end,bool enabled) {
 return enabled && timeValid && weekday>=1 && weekday<=5 && start>=0 && end<=1440 && start<end && minute>=start && minute<end;
}
inline bool textPhase(uint32_t elapsed,uint32_t interval) {return !interval || (elapsed/interval)%2==0;}
inline uint32_t textElapsed(uint32_t elapsed,uint32_t interval) {
 if(!interval)return elapsed;
 const uint32_t remainder=elapsed%(2*interval);
 return (elapsed/(2*interval))*interval+(remainder<interval?remainder:interval);
}
struct Message {
 uint8_t columns[MAX_COLUMNS] = {};
 uint16_t width=0, stepMs=80;
 uint32_t startedAt=0, durationMs=60000;
 bool active=false;
 // Glyph callback uses the existing display library font; no second font/driver.
 template<class Glyph> void start(const char* text, size_t length, uint32_t now,
                                 uint16_t speed, uint32_t duration, Glyph glyph) {
  width=0;
  for(size_t i=0;i<length && i<MAX_TEXT;++i) {
   uint8_t data[8]={};uint8_t n=glyph(uint8_t(text[i]),data);
   if(n>8)n=8;
   if(!n) {data[0]=0;n=1;}
   if(i)columns[width++]=0;
   for(uint8_t c=0;c<n;++c)columns[width++]=data[c];
  }
  stepMs=speed?speed:80;durationMs=duration;startedAt=now;active=width>0;
 }
 void stop(){active=false;}
 void expire(uint32_t now) {
  if(active && durationMs && uint32_t(now-startedAt)>=durationMs)active=false;
 }
 void frame(uint32_t rows[8],uint32_t now) const {
  memset(rows,0,8*sizeof(uint32_t));
  if(!active)return;
  const int left=width<=32 ? (32-int(width))/2 : 32-int((uint32_t(now-startedAt)/stepMs)%(uint32_t(width)+32));
  for(int x=0;x<32;++x) {
   const int source=x-left;
   if(source<0 || source>=width)continue;
   for(int y=0;y<8;++y)if(columns[source]&(1U<<y))rows[y]|=uint32_t(1)<<x;
  }
 }
};
}
