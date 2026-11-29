#pragma once
#include <stdint.h>
#include <string.h>

namespace ClockCore {
constexpr uint8_t DIGITS[10][5] = {
 {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
 {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
 {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39},
 {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
 {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}
};
inline int displayHour(int hour24, bool use24) {
 return use24 ? hour24 : (hour24 % 12 == 0 ? 12 : hour24 % 12);
}
inline void pixel(uint32_t frame[8], int x, int y) {
 if (x >= 0 && x < 32 && y >= 0 && y < 8) frame[y] |= uint32_t(1) << x;
}
inline void digit(uint32_t frame[8], int value, int x, bool valid) {
 for (int col=0; col<5; ++col) for (int y=0; y<7; ++y)
  if (valid ? (DIGITS[value][col] & (1U<<y)) : y==3) pixel(frame,x+col,y);
}
inline void face(uint32_t frame[8], bool valid, int hour24, int minute, int second,
                 bool use24, bool leadingZero, bool blinkColon) {
 memset(frame,0,8*sizeof(uint32_t));
 const int hour=displayHour(hour24,use24);
 // Center the three-digit face when the hour tens digit is hidden.
 const int offset=valid&&!leadingZero&&hour<10 ? -3 : 0;
 if (!valid || leadingZero || hour>=10) digit(frame,hour/10,2,valid);
 digit(frame,hour%10,8+offset,valid);
 digit(frame,minute/10,18+offset,valid); digit(frame,minute%10,24+offset,valid);
 if (!valid || !blinkColon || second%2==0) { pixel(frame,15+offset,2);pixel(frame,15+offset,4); }
}
inline void shift(uint32_t frame[8],int offset) {
 if(offset<=-32||offset>=32){memset(frame,0,8*sizeof(uint32_t));return;}
 for(int y=0;y<8;++y)frame[y]=offset>=0 ? frame[y]<<offset : frame[y]>>(-offset);
}
struct Point { int x,y; };
inline Point transform(int x,int y,int rotation,bool mirrorX,bool mirrorY) {
 if (mirrorX) x=7-x; if (mirrorY) y=7-y;
 switch(rotation) {
  case 1: return {7-y,x}; case 2: return {7-x,7-y}; case 3: return {y,7-x};
  default: return {x,y};
 }
}
inline void registers(const uint32_t frame[8],uint8_t data[4][8],int rotation,
                      bool reverseModules,bool mirrorX,bool mirrorY) {
 memset(data,0,4*8);
 for (int y=0;y<8;++y) for (int x=0;x<32;++x) if(frame[y]&(uint32_t(1)<<x)) {
  const int tile=reverseModules?3-x/8:x/8;
  const Point p=transform(x%8,y,rotation,mirrorX,mirrorY);
  data[tile][p.y] |= 1U<<p.x;
 }
}
}
