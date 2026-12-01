#ifndef AETHER_BATTLE_H
#define AETHER_BATTLE_H

#include "../common.h"

#define MAX_UNITS 3

enum {
    KIND_ATTACK,
    KIND_SPELL,
    KIND_GUARD,
    KIND_WALL,
    KIND_MEND,
    KIND_BASH,
    KIND_BREATH,
    KIND_ROAR
};

enum {
    TGT_FOE,
    TGT_ALL_FOES,
    TGT_ALLY,
    TGT_SELF,
    TGT_CHAIN
};

enum {
    AI_MELEE,
    AI_ARCHER,
    AI_CASTER,
    AI_BRUTE,
    AI_BOSS
};

typedef struct {
    const char* name;
    u8  kind;
    u8  target;
    u16 cost;
    u16 power;
    u8  crit;
    u8  stunChance;
    u8  sfx;
} ActionDef;

typedef struct {
    const char* name;
    s16 hp, maxhp;
    s16 mp, maxmp;
    u8 atk, def, spd;
    const ActionDef* actions;
    u8 nActions;
    u8 ai;
} UnitSpec;

typedef struct {
    const UnitSpec* spec;
    const char* name;
    s16 hp, maxhp;
    s16 mp, maxmp;
    u8 atk, def, spd;
    u8 alive;
    u8 guarding;
    u8 stunned;
    u8 enraged;
    u8 defBonus;
    const ActionDef* actions;
    u8 nActions;
    u8 ai;
    u8 sprite;
} Unit;

typedef struct {
    u8 actor;
    u8 act;
    s8 target;
} HeroPlan;

typedef struct {
    u8 side;
    u8 idx;
    u8 kind;
    s16 amount;
} BattleFx;

#define FX_NONE 0
#define FX_DMG  1
#define FX_HEAL 2
#define FX_STUN 3
#define FX_MISS 4
#define FX_DIE  5
#define FX_WALL 6
#define FX_ROAR 7

typedef void (*LogFn)(const char* msg);
typedef void (*FxFn)(const BattleFx* fx);

#define BATTLE_WAVES 5

void battleInit(u32 seed);
void battleNewGame(Unit* partyOut);
void battleSpawnWave(int wave, Unit* party, Unit* foesOut, int* foeCountOut);
void battleSetPlan(int heroIdx, u8 actionSlot, s8 target);
void battleAiPlan(Unit* foes, int foeCount, Unit* party, int partyCount);
int  battleResolveRound(Unit* party, int partyCount, Unit* foes, int foeCount,
                        HeroPlan* plans, LogFn log, FxFn fx);
u32  battleRand(void);

#endif
