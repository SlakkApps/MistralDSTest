#include "video.h"
#include "../rt/rt.h"

#define REG_KEYINPUT (*(vu16*)0x04000130)
#include "../common.h"
#include "../game/battle.h"
#include "../game/data.h"
#include "../game/sprites.h"

enum {
    ST_TITLE,
    ST_WAVE_INTRO,
    ST_COMMAND,
    ST_TARGET,
    ST_RESOLVE,
    ST_WAVE_CLEAR,
    ST_GAMEOVER,
    ST_VICTORY
};

#define KEY_A 1
#define KEY_B 2
#define KEY_RIGHT 16
#define KEY_LEFT 32

#define LOG_LINES 7

#define COLOR_BG      RGB15(3, 3, 7)
#define COLOR_PANEL   RGB15(6, 6, 12)
#define COLOR_BORDER  RGB15(12, 12, 20)
#define COLOR_TEXT    RGB15(30, 30, 30)
#define COLOR_DIM     RGB15(15, 15, 17)
#define COLOR_GOLD    RGB15(31, 26, 8)
#define COLOR_RED     RGB15(30, 5, 5)
#define COLOR_GREEN   RGB15(6, 27, 8)
#define COLOR_BLUE    RGB15(9, 14, 31)
#define COLOR_PURPLE  RGB15(24, 14, 31)
#define COLOR_YELLOW  RGB15(31, 31, 10)
#define COLOR_WHITE   RGB15(31, 31, 31)
#define COLOR_ORANGE  RGB15(31, 15, 2)

typedef struct {
    char text[64];
    u16 color;
} LogLine;

typedef struct {
    u8 side;
    u8 idx;
    u8 kind;
    s16 amount;
    s16 timer;
} ActiveFx;

static Unit party[MAX_UNITS];
static Unit foes[MAX_UNITS];
static int foeCount;
static HeroPlan plans[MAX_UNITS];
static int curHero;
static int pendingSlot;
static int state;
static int wave;
static int frame;
static int stateTimer;
static int resolveResult;
static int buttonCursor;

static LogLine logRing[LOG_LINES];
static int logHead;
static ActiveFx fxQueue[32];
static int fxCount;
static int fxPos;

static u16 prevKeys;
static u16 prevStylus;
static u32 rngSeed;

static void logLine(const char* msg)
{
    LogLine* l = &logRing[logHead];
    int i = 0;
    while (msg[i] && i < 62) { l->text[i] = msg[i]; i++; }
    l->text[i] = 0;
    l->color = COLOR_TEXT;
    logHead = (logHead + 1) % LOG_LINES;
}

static void clearLog(void)
{
    int i;
    logHead = 0;
    for (i = 0; i < LOG_LINES; i++) logRing[i].text[0] = 0;
}

static void fxCollect(const BattleFx* fx)
{
    if (fxCount >= 32) return;
    fxQueue[fxCount].side = fx->side;
    fxQueue[fxCount].idx = fx->idx;
    fxQueue[fxCount].kind = fx->kind;
    fxQueue[fxCount].amount = fx->amount;
    fxQueue[fxCount].timer = 0;
    fxCount++;
}

static void pushSfx(u8 id)
{
    ipc()->sfxRequest = id;
}

static char* fmtInt(char* p, int n)
{
    char tmp[6];
    int i = 0;
    if (n < 0) { *p++ = '-'; n = -n; }
    if (n == 0) tmp[i++] = '0';
    while (n > 0) { tmp[i++] = (char)('0' + n % 10); n /= 10; }
    while (i > 0) *p++ = tmp[--i];
    *p = 0;
    return p;
}

static void startResolve(void)
{
    int i;
    fxCount = 0;
    fxPos = 0;
    resolveResult = battleResolveRound(party, MAX_UNITS, foes, foeCount, plans, logLine, fxCollect);
    for (i = 0; i < MAX_UNITS; i++) plans[i].act = 0;
    state = ST_RESOLVE;
    stateTimer = 0;
}

static void nextWave(void)
{
    battleSpawnWave(wave, party, foes, &foeCount);
    clearLog();
    logLine("The party advances.");
    logLine("Enemies approach!");
    state = ST_WAVE_INTRO;
    stateTimer = 0;
    curHero = 0;
    buttonCursor = 0;
}

static void startNewGame(void)
{
    battleInit(rngSeed);
    battleNewGame(party);
    wave = 0;
    nextWave();
}

static void advanceHero(void)
{
    curHero++;
    buttonCursor = 0;
    while (curHero < MAX_UNITS && !party[curHero].alive) curHero++;
    if (curHero >= MAX_UNITS) {
        startResolve();
    } else {
        state = ST_COMMAND;
    }
}

static void confirmPlan(int slot, int target)
{
    plans[curHero].act = (u8)(slot + 1);
    plans[curHero].target = (s8)target;
    pushSfx(SFX_SELECT);
    advanceHero();
}

static int foeBox(int idx, int* x, int* y, int* w, int* h)
{
    if (idx < 0 || idx >= foeCount) return 0;
    *x = 64 + 64 * idx - 22;
    *y = 20;
    *w = 44;
    *h = 62;
    return 1;
}

static int heroBox(int idx, int* x, int* y, int* w, int* h)
{
    if (idx < 0 || idx >= MAX_UNITS) return 0;
    *x = 64 + 64 * idx - 22;
    *y = 94;
    *w = 44;
    *h = 64;
    return 1;
}

static int actionNeedsTarget(const ActionDef* a)
{
    return a->target == TGT_FOE || a->target == TGT_ALLY;
}

static void updateInput(u16* pressedKeys, u16* stylusTap, int* tx, int* ty)
{
    Ipc* sh = ipc();
    u16 keys = sh->keysDown;
    *pressedKeys = (u16)(keys & ~prevKeys);
    *stylusTap = 0;
    if (sh->stylus && !prevStylus) {
        *stylusTap = 1;
        *tx = sh->px;
        *ty = sh->py;
    }
    prevKeys = keys;
    prevStylus = sh->stylus;
}

static void updateState(u16 pressedKeys, u16 stylusTap, int tx, int ty)
{
    switch (state) {
    case ST_TITLE:
        if (stylusTap || (pressedKeys & KEY_A)) startNewGame();
        break;

    case ST_WAVE_INTRO:
        stateTimer++;
        if (stateTimer > 90 || stylusTap || (pressedKeys & KEY_A)) {
            state = ST_COMMAND;
            curHero = 0;
            buttonCursor = 0;
            while (curHero < MAX_UNITS && !party[curHero].alive) curHero++;
        }
        break;

    case ST_COMMAND: {
        const Unit* hero = &party[curHero];
        const ActionDef* acts = hero->actions;
        int n = hero->nActions;
        int slot = -1;
        int i;

        if (pressedKeys & KEY_LEFT) { buttonCursor = (buttonCursor + n - 1) % n; pushSfx(SFX_SELECT); }
        if (pressedKeys & KEY_RIGHT) { buttonCursor = (buttonCursor + 1) % n; pushSfx(SFX_SELECT); }
        if (pressedKeys & KEY_A) slot = buttonCursor;

        if (stylusTap) {
            for (i = 0; i < n; i++) {
                int bx = 10 + i * 62;
                if (tx >= bx && tx < bx + 58 && ty >= 160 && ty < 190) { slot = i; break; }
            }
            if (slot < 0) {
                for (i = 0; i < MAX_UNITS; i++) {
                    int x, y, w, h;
                    heroBox(i, &x, &y, &w, &h);
                    if (!party[i].alive) continue;
                    if (tx >= x && tx < x + w && ty >= y && ty < y + h) {
                        curHero = i;
                        buttonCursor = 0;
                        pushSfx(SFX_SELECT);
                        break;
                    }
                }
            }
        }

        if (slot >= 0) {
            const ActionDef* a = &acts[slot];
            if (a->cost > 0 && hero->mp < (s16)a->cost) {
                pushSfx(SFX_DEFEAT);
            } else if (actionNeedsTarget(a)) {
                pendingSlot = slot;
                state = ST_TARGET;
                buttonCursor = 0;
            } else {
                confirmPlan(slot, -1);
            }
        }
        break;
    }

    case ST_TARGET: {
        const Unit* hero = &party[curHero];
        const ActionDef* a = &hero->actions[pendingSlot];
        int allyMode = (a->target == TGT_ALLY);
        int reviveMode = allyMode && a->kind == KIND_MEND;
        int count = allyMode ? MAX_UNITS : foeCount;
        int chosen = -1;
        int i;

        if (pressedKeys & KEY_LEFT) buttonCursor = (buttonCursor + count - 1) % count;
        if (pressedKeys & KEY_RIGHT) buttonCursor = (buttonCursor + 1) % count;
        if (pressedKeys & KEY_B) { state = ST_COMMAND; buttonCursor = pendingSlot; break; }
        if (pressedKeys & KEY_A) chosen = buttonCursor;

        if (stylusTap) {
            for (i = 0; i < count; i++) {
                int x, y, w, h;
                if (allyMode) {
                    heroBox(i, &x, &y, &w, &h);
                } else {
                    if (!foes[i].alive) continue;
                    foeBox(i, &x, &y, &w, &h);
                }
                if (tx >= x && tx < x + w && ty >= y && ty < y + h) { chosen = i; break; }
            }
        }

        if (chosen >= 0) {
            if (allyMode) {
                if (!party[chosen].alive && !reviveMode) pushSfx(SFX_DEFEAT);
                else confirmPlan(pendingSlot, chosen);
            } else {
                if (!foes[chosen].alive) pushSfx(SFX_DEFEAT);
                else confirmPlan(pendingSlot, chosen);
            }
        }
        break;
    }

    case ST_RESOLVE:
        stateTimer++;
        if (fxPos < fxCount) {
            ActiveFx* f = &fxQueue[fxPos];
            f->timer++;
            if (f->timer == 1) {
                if (f->kind == FX_DMG || f->kind == FX_DIE) pushSfx(SFX_HIT);
                else if (f->kind == FX_HEAL) pushSfx(SFX_HEAL);
                else if (f->kind == FX_STUN) pushSfx(SFX_STUN);
                else if (f->kind == FX_ROAR) pushSfx(SFX_FIRE);
            }
            if (f->timer > 22) fxPos++;
        } else if (stateTimer > 30) {
            if (resolveResult == 1) {
                pushSfx(SFX_VICTORY);
                wave++;
                state = (wave >= BATTLE_WAVES) ? ST_VICTORY : ST_WAVE_CLEAR;
                stateTimer = 0;
            } else if (resolveResult == -1) {
                pushSfx(SFX_DEFEAT);
                state = ST_GAMEOVER;
                stateTimer = 0;
            } else {
                state = ST_COMMAND;
                curHero = 0;
                while (curHero < MAX_UNITS && !party[curHero].alive) curHero++;
                buttonCursor = 0;
            }
        }
        break;

    case ST_WAVE_CLEAR:
        stateTimer++;
        if (stateTimer > 45 && (stylusTap || (pressedKeys & KEY_A))) nextWave();
        break;

    case ST_GAMEOVER:
    case ST_VICTORY:
        stateTimer++;
        if (stateTimer > 45 && (stylusTap || (pressedKeys & KEY_A))) state = ST_TITLE;
        break;
    }
}

static int spriteFlashFor(u8 side, u8 idx)
{
    if (state == ST_RESOLVE && fxPos < fxCount) {
        const ActiveFx* a = &fxQueue[fxPos];
        if (a->side == side && a->idx == idx && (a->kind == FX_DMG || a->kind == FX_DIE) && a->timer < 12)
            return 1;
    }
    return 0;
}

static void drawPopupFor(u16* fb, u8 side, u8 idx, int baseY, u8 wantKind, u16 color)
{
    if (state != ST_RESOLVE || fxPos >= fxCount) return;
    {
        const ActiveFx* a = &fxQueue[fxPos];
        if (a->side == side && a->idx == idx && a->kind == wantKind && a->timer > 4 && a->timer < 22) {
            char buf[8];
            char* p = buf;
            p = fmtInt(p, a->amount);
            videoPopup(fb, 64 + 64 * idx - 8, baseY - (a->timer - 4) / 2, buf, color, a->timer - 4);
        }
    }
}

static void drawBattleScene(u16* fb)
{
    int i;

    videoClear(fb, COLOR_BG);

    videoFillRect(fb, 0, 0, SCREEN_W, 14, COLOR_PANEL);
    videoRectOutline(fb, 0, 0, SCREEN_W, 14, COLOR_BORDER);
    {
        char buf[24];
        char* p = buf;
        const char* w = "Wave ";
        while (*w) *p++ = *w++;
        p = fmtInt(p, wave + 1);
        videoText(fb, 8, 3, buf, COLOR_GOLD, 0, 1, 1);
    }

    videoFillRect(fb, 0, 84, SCREEN_W, 2, COLOR_BORDER);
    videoFillRect(fb, 0, 155, SCREEN_W, 2, COLOR_BORDER);

    if (state == ST_TARGET) {
        const ActionDef* a = &party[curHero].actions[pendingSlot];
        if (a->target == TGT_FOE && buttonCursor < foeCount) {
            int x, y, w, h;
            foeBox(buttonCursor, &x, &y, &w, &h);
            videoRectOutline(fb, x, y, w, h, (frame & 8) ? COLOR_YELLOW : COLOR_ORANGE);
        }
    }

    for (i = 0; i < foeCount; i++) {
        const Unit* f = &foes[i];
        int cx = 64 + 64 * i;
        if (f->alive) {
            const Art* art = foeArtList[f->sprite];
            int flash = spriteFlashFor(0, (u8)i);
            videoSpriteArt(fb, art->rows, art->pal, cx - 16, 26, 2, flash);
            videoText(fb, cx - videoTextWidth(f->name, 1) / 2, 60, f->name, COLOR_TEXT, 0, 1, 1);
            videoBar(fb, cx - 24, 70, 48, 5, f->hp, f->maxhp, COLOR_RED);
            drawPopupFor(fb, 0, (u8)i, 30, FX_DMG, COLOR_RED);
            if (state == ST_TARGET) {
                const ActionDef* a = &party[curHero].actions[pendingSlot];
                if (a->target == TGT_FOE) {
                    videoText(fb, cx - 4, 16, "v", (buttonCursor == i) ? COLOR_YELLOW : COLOR_DIM, 0, 1, 1);
                }
            }
        }
    }

    for (i = 0; i < MAX_UNITS; i++) {
        const Unit* h = &party[i];
        int cx = 64 + 64 * i;
        int isCur = (state == ST_COMMAND || state == ST_TARGET) && i == curHero;
        if (h->alive) {
            const Art* art = heroArtList[h->sprite];
            int flash = spriteFlashFor(1, (u8)i);
            videoSpriteArt(fb, art->rows, art->pal, cx - 16, 100, 2, flash);
            videoText(fb, cx - videoTextWidth(h->name, 1) / 2, 134, h->name,
                      isCur ? COLOR_YELLOW : COLOR_TEXT, 0, 1, 1);
            videoBar(fb, cx - 24, 143, 48, 5, h->hp, h->maxhp, COLOR_GREEN);
            videoBar(fb, cx - 24, 150, 48, 3, h->mp, h->maxmp, COLOR_BLUE);
            if (isCur) videoText(fb, cx - 4, 88, "^", COLOR_YELLOW, 0, 1, 1);
            if (h->stunned) videoText(fb, cx + 12, 90, "Zz", COLOR_PURPLE, 0, 1, 1);
        } else {
            videoText(fb, cx - videoTextWidth(h->name, 1) / 2, 134, h->name, COLOR_DIM, 0, 1, 1);
            videoBar(fb, cx - 24, 143, 48, 5, 0, h->maxhp, COLOR_GREEN);
        }
        drawPopupFor(fb, 1, (u8)i, 104, FX_DMG, COLOR_RED);
        drawPopupFor(fb, 1, (u8)i, 104, FX_HEAL, COLOR_GREEN);
    }
}

static void drawCommandPanel(u16* fb)
{
    const Unit* hero;
    const ActionDef* acts;
    int i;

    videoFillRect(fb, 0, 157, SCREEN_W, 35, COLOR_PANEL);
    videoRectOutline(fb, 0, 157, SCREEN_W, 35, COLOR_BORDER);

    if (state == ST_COMMAND) {
        hero = &party[curHero];
        acts = hero->actions;
        for (i = 0; i < hero->nActions; i++) {
            const ActionDef* a = &acts[i];
            int bx = 10 + i * 62;
            int selected = (i == buttonCursor);
            int disabled = (a->cost > 0 && hero->mp < (s16)a->cost);
            u16 fill = disabled ? RGB15(4, 4, 7) : (selected ? RGB15(10, 9, 20) : RGB15(8, 8, 15));
            u16 border = selected ? COLOR_YELLOW : COLOR_BORDER;
            u16 label = disabled ? COLOR_DIM : (selected ? COLOR_WHITE : COLOR_TEXT);
            char cost[8];
            char* p = cost;
            videoFillRect(fb, bx, 162, 58, 28, fill);
            videoRectOutline(fb, bx, 162, 58, 28, border);
            videoText(fb, bx + 29 - videoTextWidth(a->name, 1) / 2, 166, a->name, label, 0, 1, 1);
            if (a->cost > 0) {
                p = fmtInt(p, a->cost);
                *p++ = 'm';
                *p = 0;
                videoText(fb, bx + 29 - videoTextWidth(cost, 1) / 2, 179, cost,
                          disabled ? COLOR_DIM : COLOR_BLUE, 0, 1, 1);
            }
        }
    } else if (state == ST_TARGET) {
        const Unit* hero = &party[curHero];
        const ActionDef* a = &hero->actions[pendingSlot];
        videoText(fb, 8, 170, "Choose a target for", COLOR_TEXT, 0, 1, 1);
        videoText(fb, 8 + videoTextWidth("Choose a target for ", 1), 170, a->name, COLOR_YELLOW, 0, 1, 1);
        videoText(fb, 200, 170, "B=back", COLOR_DIM, 0, 1, 1);
    } else if (state == ST_RESOLVE) {
        if (fxPos < fxCount) videoText(fb, 96, 170, "Resolving...", COLOR_GOLD, 0, 1, 1);
    }
}

static void drawTopScreen(u16* fb)
{
    int i;

    videoClear(fb, RGB15(2, 2, 5));

    videoFillRect(fb, 0, 0, SCREEN_W, 13, COLOR_PANEL);
    videoRectOutline(fb, 0, 0, SCREEN_W, 13, COLOR_BORDER);
    videoText(fb, 8, 2, "AETHER KNIGHTS", COLOR_GOLD, 0, 1, 1);
    videoText(fb, 180, 2, "Wave", COLOR_DIM, 0, 1, 1);
    {
        char buf[8];
        char* p = buf;
        p = fmtInt(p, wave + 1);
        videoText(fb, 212, 2, buf, COLOR_GOLD, 0, 1, 1);
    }

    videoFillRect(fb, 0, 15, SCREEN_W, 58, COLOR_PANEL);
    videoRectOutline(fb, 0, 15, SCREEN_W, 58, COLOR_BORDER);
    videoText(fb, 8, 17, "Party", COLOR_YELLOW, 0, 1, 1);
    for (i = 0; i < MAX_UNITS; i++) {
        const Unit* h = &party[i];
        int y = 28 + i * 15;
        u16 nc = h->alive ? COLOR_TEXT : COLOR_DIM;
        char buf[12];
        char* p;
        videoText(fb, 8, y, h->name, nc, 0, 1, 1);
        videoBar(fb, 96, y, 70, 7, h->hp, h->maxhp, COLOR_GREEN);
        videoBar(fb, 96, y + 8, 70, 4, h->mp, h->maxmp, COLOR_BLUE);
        if (h->stunned) videoText(fb, 172, y, "STUN", COLOR_PURPLE, 0, 1, 1);
        else if (!h->alive) videoText(fb, 172, y, "KO", COLOR_RED, 0, 1, 1);
        p = buf;
        p = fmtInt(p, h->hp);
        *p++ = '/';
        p = fmtInt(p, h->maxhp);
        videoText(fb, 172, y + 8, buf, COLOR_DIM, 0, 1, 1);
    }

    videoFillRect(fb, 0, 75, SCREEN_W, 46, COLOR_PANEL);
    videoRectOutline(fb, 0, 75, SCREEN_W, 46, COLOR_BORDER);
    videoText(fb, 8, 77, "Enemies", COLOR_RED, 0, 1, 1);
    for (i = 0; i < foeCount; i++) {
        const Unit* f = &foes[i];
        int y = 88 + i * 11;
        u16 nc = f->alive ? COLOR_TEXT : COLOR_DIM;
        videoText(fb, 8, y, f->name, nc, 0, 1, 1);
        videoBar(fb, 90, y, 56, 7, f->hp, f->maxhp, COLOR_RED);
    }

    videoFillRect(fb, 0, 123, SCREEN_W, 69, COLOR_PANEL);
    videoRectOutline(fb, 0, 123, SCREEN_W, 69, COLOR_BORDER);
    for (i = 0; i < LOG_LINES; i++) {
        int li = (logHead + i) % LOG_LINES;
        if (logRing[li].text[0]) {
            videoText(fb, 6, 126 + i * 9, logRing[li].text, logRing[li].color, 0, 1, 1);
        }
    }
}

static void drawOverlayState(u16* fb)
{
    switch (state) {
    case ST_TITLE:
        videoClear(fb, RGB15(2, 2, 6));
        videoText(fb, 128 - videoTextWidth("AETHER KNIGHTS", 2) / 2, 26, "AETHER KNIGHTS", COLOR_GOLD, 0, 1, 2);
        videoText(fb, 128 - videoTextWidth("A Tale of Blades and Sorcery", 1) / 2, 46, "A Tale of Blades and Sorcery", COLOR_TEXT, 0, 1, 1);
        videoSpriteArt(fb, ART_KNIGHT.rows, ART_KNIGHT.pal, 64 - 16, 78, 2, 0);
        videoSpriteArt(fb, ART_WIZARD.rows, ART_WIZARD.pal, 128 - 16, 78, 2, 0);
        videoSpriteArt(fb, ART_SORCERER.rows, ART_SORCERER.pal, 192 - 16, 78, 2, 0);
        if (frame & 32)
            videoText(fb, 128 - videoTextWidth("Tap the screen to begin", 1) / 2, 146, "Tap the screen to begin", COLOR_YELLOW, 0, 1, 1);
        videoText(fb, 128 - videoTextWidth("D-Pad and A also work", 1) / 2, 166, "D-Pad and A also work", COLOR_DIM, 0, 1, 1);
        break;

    case ST_WAVE_CLEAR:
        videoFillRect(fb, 48, 70, 160, 44, RGB15(0, 0, 0));
        videoRectOutline(fb, 48, 70, 160, 44, COLOR_GOLD);
        videoText(fb, 128 - videoTextWidth("VICTORY!", 2) / 2, 78, "VICTORY!", COLOR_GOLD, 0, 1, 2);
        videoText(fb, 128 - videoTextWidth("The party recovers", 1) / 2, 100, "The party recovers", COLOR_TEXT, 0, 1, 1);
        videoText(fb, 128 - videoTextWidth("Tap to continue", 1) / 2, 110, "Tap to continue", COLOR_DIM, 0, 1, 1);
        break;

    case ST_GAMEOVER:
        videoFillRect(fb, 0, 0, SCREEN_W, SCREEN_H, RGB15(2, 0, 0));
        videoText(fb, 128 - videoTextWidth("DEFEAT", 3) / 2, 56, "DEFEAT", COLOR_RED, 0, 1, 3);
        videoText(fb, 128 - videoTextWidth("The realm falls to darkness", 1) / 2, 100, "The realm falls to darkness", COLOR_TEXT, 0, 1, 1);
        if (frame & 32)
            videoText(fb, 128 - videoTextWidth("Tap to try again", 1) / 2, 140, "Tap to try again", COLOR_YELLOW, 0, 1, 1);
        break;

    case ST_VICTORY:
        videoFillRect(fb, 0, 0, SCREEN_W, SCREEN_H, RGB15(0, 2, 1));
        videoText(fb, 128 - videoTextWidth("THE REALM IS SAVED", 2) / 2, 36, "THE REALM IS SAVED", COLOR_GOLD, 0, 1, 2);
        videoText(fb, 128 - videoTextWidth("Pyrraxis the Dragon is slain.", 1) / 2, 76, "Pyrraxis the Dragon is slain.", COLOR_TEXT, 0, 1, 1);
        videoText(fb, 128 - videoTextWidth("The knight, the wizard and the", 1) / 2, 92, "The knight, the wizard and the", COLOR_TEXT, 0, 1, 1);
        videoText(fb, 128 - videoTextWidth("sorcerer are heroes of Aether.", 1) / 2, 104, "sorcerer are heroes of Aether.", COLOR_TEXT, 0, 1, 1);
        if (frame & 32)
            videoText(fb, 128 - videoTextWidth("Tap for title screen", 1) / 2, 150, "Tap for title screen", COLOR_YELLOW, 0, 1, 1);
        break;

    default:
        break;
    }
}

void main(void)
{
    u32 i;
    Ipc* sh = ipc();

    videoInit();

    for (i = 0; i < 8; i++) vblankWait();

    rngSeed = 0;
    for (i = 0; i < 512 && sh->magic != IPC_MAGIC; i++) {
        vblankWait();
        rngSeed += 7919u;
    }
    rngSeed += (u32)REG_KEYINPUT * 31u + 12345u;

    for (i = 0; i < LOG_LINES; i++) logRing[i].text[0] = 0;
    state = ST_TITLE;
    wave = 0;
    curHero = 0;
    foeCount = 0;
    prevKeys = 0xFFFF;
    prevStylus = 0;

    while (1) {
        u16 pressedKeys;
        u16 stylusTap;
        int tx = 0, ty = 0;

        vblankWait();
        frame++;
        updateInput(&pressedKeys, &stylusTap, &tx, &ty);
        updateState(pressedKeys, stylusTap, tx, ty);

        if (state == ST_TITLE || state == ST_GAMEOVER || state == ST_VICTORY) {
            drawOverlayState(videoMainFb());
            if (state == ST_TITLE) {
                videoClear(videoSubFb(), RGB15(2, 2, 6));
                videoText(videoSubFb(), 128 - videoTextWidth("AETHER KNIGHTS", 2) / 2, 60, "AETHER KNIGHTS", COLOR_GOLD, 0, 1, 2);
            }
        } else {
            u16* fb = videoMainFb();
            drawTopScreen(videoSubFb());
            drawBattleScene(fb);
            drawCommandPanel(fb);
            if (state == ST_WAVE_CLEAR) drawOverlayState(fb);
        }
    }
}
