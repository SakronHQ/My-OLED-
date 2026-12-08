#pragma once
#include <cstdint>
extern const uint8_t u8g2_font_6x12_tr[];
#define U8G2_DRAW_ALL 15
class U8G2 {
public:
 void clearBuffer();
 void drawDisc(uint16_t,uint16_t,uint16_t,uint8_t=U8G2_DRAW_ALL);
 void drawCircle(uint16_t,uint16_t,uint16_t,uint8_t=U8G2_DRAW_ALL);
 void drawFilledEllipse(uint16_t,uint16_t,uint16_t,uint16_t,uint8_t=U8G2_DRAW_ALL);
 void drawPixel(uint16_t,uint16_t);
 void drawLine(uint16_t,uint16_t,uint16_t,uint16_t);
 void drawHLine(uint16_t,uint16_t,uint16_t);
 void drawVLine(uint16_t,uint16_t,uint16_t);
 void drawBox(uint16_t,uint16_t,uint16_t,uint16_t);
 void drawFrame(uint16_t,uint16_t,uint16_t,uint16_t);
 void drawRFrame(uint16_t,uint16_t,uint16_t,uint16_t,uint16_t);
 void drawTriangle(int16_t,int16_t,int16_t,int16_t,int16_t,int16_t);
 void setDrawColor(uint8_t);
 void setFont(const uint8_t*);
 void drawStr(uint16_t,uint16_t,const char*);
};
