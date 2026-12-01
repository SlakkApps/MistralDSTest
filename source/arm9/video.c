#include "video.h"
#include "font8x8.h"
#define GLYPHS font8x8_basic

#define REG_DISPCNT    (*(vu32*)0x04000000)
#define REG_DISPCNT_SUB (*(vu32*)0x04001000)
#define REG_BG2CNT     (*(vu16*)0x0400000C)
#define REG_BG2CNT_SUB (*(vu16*)0x0400100C)
#define REG_VRAM_A_CR  (*(vu8*)0x04000240)
#define REG_VRAM_C_CR  (*(vu8*)0x04000242)
#define REG_POWERCNT   (*(vu16*)0x04000304)
#define REG_DISPSTAT   (*(vu16*)0x04000004)

#define DISP_MODE(n)    ((n) & 7)
#define DISP_BG2        0x0400u
#define VRAM_CR_ENABLE  0x80
#define VRAM_CR_ABG     0x01
#define VRAM_CR_BBG     0x04

#define FB_MAIN 0x06800000
#define FB_SUB  0x06860000


void videoInit(void)
{
    REG_POWERCNT |= 0x0203;
    REG_VRAM_A_CR = VRAM_CR_ENABLE | VRAM_CR_ABG;
    REG_VRAM_C_CR = VRAM_CR_ENABLE | VRAM_CR_BBG;
    REG_BG2CNT = 0x0000;
    REG_BG2CNT_SUB = 0x0000;
    REG_DISPCNT = DISP_MODE(5) | DISP_BG2;
    REG_DISPCNT_SUB = DISP_MODE(5) | DISP_BG2;
}

u16* videoMainFb(void) { return (u16*)FB_MAIN; }
u16* videoSubFb(void) { return (u16*)FB_SUB; }

void videoClear(u16* fb, u16 color)
{
    int i;
    for (i = 0; i < SCREEN_W * SCREEN_H; i++) fb[i] = color;
}

void videoFillRect(u16* fb, int x, int y, int w, int h, u16 color)
{
    int ix, iy;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    if (w <= 0 || h <= 0) return;
    for (iy = y; iy < y + h; iy++) {
        u16* row = fb + iy * 256;
        for (ix = x; ix < x + w; ix++) row[ix] = color;
    }
}

void videoRectOutline(u16* fb, int x, int y, int w, int h, u16 color)
{
    videoFillRect(fb, x, y, w, 1, color);
    videoFillRect(fb, x, y + h - 1, w, 1, color);
    videoFillRect(fb, x, y, 1, h, color);
    videoFillRect(fb, x + w - 1, y, 1, h, color);
}

static void drawGlyph(u16* fb, int x, int y, char ch, u16 color, u16 bg, int transparent, int scale)
{
    const char* rows = GLYPHS[(u8)ch & 0x7F];
    int gx, gy, sx, sy;
    for (gy = 0; gy < 8; gy++) {
        for (gx = 0; gx < 8; gx++) {
            int on = (rows[gy] >> gx) & 1;
            if (!on && transparent) continue;
            u16 c = on ? color : bg;
            for (sy = 0; sy < scale; sy++)
                for (sx = 0; sx < scale; sx++)
                    videoFillRect(fb, x + gx * scale + sx, y + gy * scale + sy, 1, 1, c);
        }
    }
}

void videoText(u16* fb, int x, int y, const char* s, u16 color, u16 bg, int transparent, int scale)
{
    while (*s) {
        drawGlyph(fb, x, y, *s, color, bg, transparent, scale);
        s++;
        x += 8 * scale;
    }
}

int videoTextWidth(const char* s, int scale)
{
    int n = 0;
    while (*s++) n++;
    return n * 8 * scale;
}

void videoBar(u16* fb, int x, int y, int w, int h, int value, int max, u16 fillColor)
{
    int filled;
    u16 back = RGB15(4, 4, 6);
    u16 border = RGB15(10, 10, 14);
    if (value < 0) value = 0;
    if (value > max) value = max;
    videoFillRect(fb, x, y, w, h, back);
    filled = max > 0 ? ((w - 2) * value) / max : 0;
    if (filled > 0) videoFillRect(fb, x + 1, y + 1, filled, h - 2, fillColor);
    videoRectOutline(fb, x, y, w, h, border);
}

void videoSpriteArt(u16* fb, const char* const* rows, const u16* pal, int x, int y, int scale, int flash)
{
    int gx, gy;
    for (gy = 0; gy < 16; gy++) {
        for (gx = 0; gx < 16; gx++) {
            char c = rows[gy][gx];
            int sx, sy;
            u16 color;
            if (c == '.' || c == 0) continue;
            color = pal[(c - 'A') & 7];
            if (flash && (flash & 1)) color = RGB15(31, 31, 31);
            for (sy = 0; sy < scale; sy++)
                for (sx = 0; sx < scale; sx++)
                    videoFillRect(fb, x + gx * scale + sx, y + gy * scale + sy, 1, 1, color);
        }
    }
}

void videoPopup(u16* fb, int x, int y, const char* text, u16 color, int fade)
{
    if (fade >= 22) return;
    if (fade < 11) videoText(fb, x, y, text, color, RGB15(0, 0, 0), 1, 1);
    else videoText(fb, x, y, text, RGB15(10, 10, 10), RGB15(0, 0, 0), 1, 1);
}

void vblankWait(void);

void vblankWait(void)
{
    while (REG_DISPSTAT & 0x0001) { }
    while (!(REG_DISPSTAT & 0x0001)) { }
}
