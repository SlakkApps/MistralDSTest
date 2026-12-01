/*
 * ARM7 core: touch screen (TSC2046 over SPI), button polling, PSG sound effects.
 * Touch read algorithm adapted from libnds (zlib license, devkitPro).
 */
#include "../common.h"
#include "../rt/rt.h"

#define REG_KEYINPUT   (*(vu16*)0x04000130)
#define REG_KEYXY      (*(vu16*)0x04000136)
#define REG_VCOUNT     (*(vu16*)0x04000006)
#define REG_SPICNT     (*(vu16*)0x040001C0)
#define REG_SPIDATA    (*(vu16*)0x040001C2)
#define REG_POWERCNT   (*(vu16*)0x04000304)
#define REG_SOUNDCNT   (*(vu16*)0x04000500)
#define REG_SOUNDBIAS  (*(vu32*)0x04000504)

#define SPI_ENABLE      0x8000
#define SPI_BUSY        0x0080
#define SPI_BAUD_2MHZ   0x0400
#define SPI_DEVICE_TOUCH 0x0200
#define SPI_CONTINUOUS  0x0400

#define TSC_MEASURE_Y   0x90
#define TSC_MEASURE_X   0xD0

#define CH8_BASE       0x04000480
#define CH8_VOL        (*(vu8*)(CH8_BASE))
#define CH8_PAN        (*(vu8*)(CH8_BASE + 2))
#define CH8_CR         (*(vu32*)(CH8_BASE + 4))
#define CH8_TMR        (*(vu16*)(CH8_BASE + 8))

#define PSG_ENABLE     0x80000000u
#define PSG_REPEAT     (1u << 27)
#define PSG_FORMAT     (3u << 29)

#define PD_CAL_BASE 0x027FFC80

typedef struct {
    u16 calX1, calY1;
    u8  calX1px, calY1px;
    u16 calX2, calY2;
    u8  calX2px, calY2px;
} TouchCal;

typedef struct {
    u16 freq;
    u8  duty;
    u8  frames;
    u8  vol;
} SfxDef;

static const SfxDef sfxTable[] = {
    { 880,   3, 2, 100 },
    { 220,   2, 4, 110 },
    { 700,   2, 3, 110 },
    { 150,   7, 7, 120 },
    { 1400,  1, 5, 110 },
    { 560,   0, 8, 100 },
    { 660,   3, 14, 110 },
    { 110,   6, 18, 120 },
    { 330,   5, 6, 110 },
};

static void serialWaitBusy(void)
{
    while (REG_SPICNT & SPI_BUSY) { }
}

static u16 tscRead(u16 cmd)
{
    u16 hi, lo;
    serialWaitBusy();
    REG_SPICNT = SPI_ENABLE | SPI_BAUD_2MHZ | SPI_DEVICE_TOUCH | SPI_CONTINUOUS;
    REG_SPIDATA = cmd;
    serialWaitBusy();
    REG_SPIDATA = 0;
    serialWaitBusy();
    hi = REG_SPIDATA;
    REG_SPICNT = SPI_ENABLE | SPI_BAUD_2MHZ | SPI_DEVICE_TOUCH;
    REG_SPIDATA = 0;
    serialWaitBusy();
    lo = REG_SPIDATA >> 3;
    return ((hi & 0x7F) << 5) | lo;
}

static s32 xscale, yscale, xoffset, yoffset;

static void touchCalibInit(void)
{
    TouchCal* pd = (TouchCal*)(PD_CAL_BASE + 0x58);
    s32 x1 = pd->calX1, y1 = pd->calY1, x2 = pd->calX2, y2 = pd->calY2;

    if (x2 - x1 < 100 || y2 - y1 < 100) {
        x1 = 200; y1 = 200; x2 = 3800; y2 = 3700;
    }
    xscale = (((s32)pd->calX2px - (s32)pd->calX1px) << 19) / (x2 - x1);
    yscale = (((s32)pd->calY2px - (s32)pd->calY1px) << 19) / (y2 - y1);
    if (xscale <= 0) xscale = (255 << 19) / 3600;
    if (yscale <= 0) yscale = (191 << 19) / 3500;
    xoffset = ((x1 + x2) * xscale - (((s32)pd->calX1px + (s32)pd->calX2px) << 19)) / 2;
    yoffset = ((y1 + y2) * yscale - (((s32)pd->calY1px + (s32)pd->calY2px) << 19)) / 2;
}

static void startSfx(u8 id)
{
    const SfxDef* d;
    if (id == SFX_NONE || id > 9) return;
    d = &sfxTable[id - 1];
    CH8_TMR = (u16)(-__aeabi_idiv(0x1000000, d->freq));
    CH8_PAN = 64;
    CH8_VOL = d->vol;
    CH8_CR = PSG_ENABLE | PSG_FORMAT | ((u32)d->duty << 24) | PSG_REPEAT;
}

static void tickSfx(u8 id, u32* remaining)
{
    const SfxDef* d;
    u32 dur;
    if (id == SFX_NONE || id > 9) return;
    d = &sfxTable[id - 1];
    dur = d->frames;
    if (*remaining == 0) return;
    (*remaining)--;
    if (*remaining == 0) {
        CH8_CR = 0;
        CH8_VOL = 0;
    } else {
        CH8_VOL = (u8)__aeabi_uidiv((u32)d->vol * (*remaining), dur);
    }
}

void main(void)
{
    Ipc* sh = ipc();
    u8 curSfx = SFX_NONE;
    u32 sfxLeft = 0;

    REG_POWERCNT |= 0x0001;
    REG_SOUNDCNT = 0x807F;
    REG_SOUNDBIAS = 0x200;

    touchCalibInit();

    sh->magic = IPC_MAGIC;
    sh->arm7Alive = 1;
    sh->stylus = 0;
    sh->sfxRequest = SFX_NONE;

    while (1) {
        while (REG_VCOUNT != 191) { }
        while (REG_VCOUNT == 191) { }

        sh->keysDown = (u16)((~REG_KEYINPUT) & 0x03FF);

        if (!(REG_KEYXY & 0x40)) {
            s32 rawx = (s16)tscRead(TSC_MEASURE_X | 1);
            s32 rawy = (s16)tscRead(TSC_MEASURE_Y | 1);
            s32 px = (rawx * xscale - xoffset + xscale / 2) >> 19;
            s32 py = (rawy * yscale - yoffset + yscale / 2) >> 19;
            if (px < 0) px = 0;
            if (py < 0) py = 0;
            if (px > 255) px = 255;
            if (py > 191) py = 191;
            sh->stylus = 1;
            sh->px = (u16)px;
            sh->py = (u16)py;
        } else {
            sh->stylus = 0;
        }

        if (sh->sfxRequest) {
            curSfx = sh->sfxRequest;
            sh->sfxRequest = SFX_NONE;
            startSfx(curSfx);
            sfxLeft = (curSfx <= 9) ? sfxTable[curSfx - 1].frames : 0;
        }
        if (curSfx != SFX_NONE) {
            tickSfx(curSfx, &sfxLeft);
            if (sfxLeft == 0) curSfx = SFX_NONE;
        }
    }
}
