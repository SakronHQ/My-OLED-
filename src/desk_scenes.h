#pragma once
#include <U8g2lib.h>

namespace desk {
void train(U8G2& d, uint32_t now);
void riverBoat(U8G2& d, uint32_t now);
void cableCar(U8G2& d, uint32_t now);
void nightCity(U8G2& d, uint32_t now);
void rocket(U8G2& d, uint32_t now);
void bicycle(U8G2& d, uint32_t now);
void lighthouse(U8G2& d, uint32_t now);
void rain(U8G2& d, uint32_t now, int x, int y, int w, int h);
void startAquarium(uint32_t now);
void feedFish(int x);
void aquarium(U8G2& d, uint32_t now);
void startFlipClock();
bool flipClock(U8G2& d, uint32_t now, int minuteOfDay);
void startLander(uint32_t now);
void thrust();
void lander(U8G2& d, uint32_t now);
}
