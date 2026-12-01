#ifndef AETHER_VIDEO_H
#define AETHER_VIDEO_H

#include "../common.h"

#define SCREEN_W 256
#define SCREEN_H 192

#define RGB15(r,g,b) (u16)(0x8000u | ((b)&0x1F) | (((g)&0x1F)<<5) | (((r)&0x1F)<<10))

u16* videoMainFb(void);
u16* videoSubFb(void);

void videoInit(void);
void videoClear(u16* fb, u16 color);
void videoFillRect(u16* fb, int x, int y, int w, int h, u16 color);
void videoRectOutline(u16* fb, int x, int y, int w, int h, u16 color);
void videoText(u16* fb, int x, int y, const char* s, u16 color, u16 bg, int transparent, int scale);
int  videoTextWidth(const char* s, int scale);
void videoBar(u16* fb, int x, int y, int w, int h, int value, int max, u16 fillColor);
void videoSpriteArt(u16* fb, const char* const* rows, const u16* pal, int x, int y, int scale, int flash);
void vblankWait(void);
void videoPopup(u16* fb, int x, int y, const char* text, u16 color, int fade);

#endif
