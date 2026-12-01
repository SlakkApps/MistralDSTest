#ifndef AETHER_DATA_H
#define AETHER_DATA_H

#include "battle.h"

#define SPR_KNIGHT   0
#define SPR_WIZARD   1
#define SPR_SORCERER 2
#define SPR_GOBLIN   0
#define SPR_ARCHER   1
#define SPR_SKELETON 2
#define SPR_DARKMAGE 3
#define SPR_OGRE     4
#define SPR_DRAGON   5

#define POW(n) ((u16)((n) * 100u))

static const ActionDef knightActs[] = {
    { "Strike",      KIND_ATTACK, TGT_FOE,   0, POW(100), 8,  0,  SFX_SLASH },
    { "Shield Bash", KIND_BASH,   TGT_FOE,   2, POW(75),  0,  45, SFX_HIT },
    { "Iron Wall",   KIND_WALL,   TGT_SELF,  3, 0,        0,  0,  SFX_SELECT },
    { "Guard",       KIND_GUARD,  TGT_SELF,  0, 0,        0,  0,  SFX_NONE }
};

static const ActionDef wizardActs[] = {
    { "Arcane Bolt", KIND_ATTACK, TGT_FOE,   0, POW(90),  5,  0,  SFX_ZAP },
    { "Fireball",    KIND_SPELL,  TGT_FOE,   5, POW(17),  0,  0,  SFX_FIRE },
    { "Flame Nova",  KIND_SPELL,  TGT_ALL_FOES, 8, POW(9), 0, 0, SFX_FIRE },
    { "Guard",       KIND_GUARD,  TGT_SELF,  0, 0,        0,  0,  SFX_NONE }
};

static const ActionDef sorcererActs[] = {
    { "Arcane Bolt", KIND_ATTACK, TGT_FOE,   0, POW(90),  5,  0,  SFX_ZAP },
    { "Chain Bolt",  KIND_SPELL,  TGT_CHAIN, 6, POW(12),  0,  0,  SFX_ZAP },
    { "Mend",        KIND_MEND,   TGT_ALLY,  5, POW(16),  0,  0,  SFX_HEAL },
    { "Guard",       KIND_GUARD,  TGT_SELF,  0, 0,        0,  0,  SFX_NONE }
};

static const ActionDef goblinActs[] = {
    { "Claw", KIND_ATTACK, TGT_FOE, 0, POW(100), 5, 0, SFX_HIT }
};

static const ActionDef archerActs[] = {
    { "Arrow", KIND_ATTACK, TGT_FOE, 0, POW(90), 20, 0, SFX_HIT }
};

static const ActionDef skeletonActs[] = {
    { "Bone Slash", KIND_ATTACK, TGT_FOE, 0, POW(100), 15, 0, SFX_SLASH }
};

static const ActionDef darkmageActs[] = {
    { "Shadow Bolt", KIND_SPELL,  TGT_FOE, 0, POW(9), 0, 0, SFX_ZAP },
    { "Dark Touch",  KIND_ATTACK, TGT_FOE, 0, POW(60), 0, 0, SFX_HIT }
};

static const ActionDef ogreActs[] = {
    { "Crush", KIND_ATTACK, TGT_FOE, 0, POW(120), 5, 0, SFX_HIT }
};

static const ActionDef dragonActs[] = {
    { "Maul",        KIND_ATTACK, TGT_FOE, 0, POW(100), 10, 0, SFX_SLASH },
    { "Fire Breath", KIND_BREATH, TGT_ALL_FOES, 0, POW(8), 0, 0, SFX_FIRE },
    { "Terrifying Roar", KIND_ROAR, TGT_SELF, 0, 0, 0, 0, SFX_STUN }
};

#define HERO_SPEC(name_, hp_, mp_, atk_, def_, spd_, acts_) \
    { name_, hp_, hp_, mp_, mp_, atk_, def_, spd_, acts_, (u8)(sizeof(acts_)/sizeof(acts_[0])), AI_MELEE }

static const UnitSpec HERO_SPECS[MAX_UNITS] = {
    HERO_SPEC("Sir Rowan", 50, 8,  10, 6, 4, knightActs),
    HERO_SPEC("Elara",     30, 18, 4, 3, 6, wizardActs),
    HERO_SPEC("Malis",     32, 22, 5, 4, 7, sorcererActs)
};

#define FOE_SPEC(name_, hp_, atk_, def_, spd_, acts_, ai_) \
    { name_, hp_, hp_, 0, 0, atk_, def_, spd_, acts_, (u8)(sizeof(acts_)/sizeof(acts_[0])), ai_ }

static const UnitSpec GOBLIN_SPEC   = FOE_SPEC("Goblin",     16, 6,  2, 5, goblinActs,   AI_MELEE);
static const UnitSpec ARCHER_SPEC   = FOE_SPEC("Gob Archer", 12, 6,  1, 9, archerActs,   AI_ARCHER);
static const UnitSpec SKELETON_SPEC = FOE_SPEC("Skeleton",   18, 7,  3, 6, skeletonActs, AI_MELEE);
static const UnitSpec DARKMAGE_SPEC = FOE_SPEC("Dark Adept", 16, 5,  3, 7, darkmageActs, AI_CASTER);
static const UnitSpec OGRE_SPEC     = FOE_SPEC("Ogre",       36, 10, 5, 3, ogreActs,     AI_BRUTE);
static const UnitSpec DRAGON_SPEC   = FOE_SPEC("Pyrraxis",   65, 11, 6, 8, dragonActs,   AI_BOSS);

typedef struct {
    const UnitSpec* spec;
    u8 sprite;
} FoeEntry;

typedef struct {
    FoeEntry foes[MAX_UNITS];
    u8 count;
} WaveDef;

#define WAVE(...) { { __VA_ARGS__ }, (u8)(sizeof((FoeEntry[]){ __VA_ARGS__ })/sizeof(FoeEntry)) }

#define F(s) { &s##_SPEC, SPR_##s }

static const WaveDef WAVES[BATTLE_WAVES] = {
    WAVE(F(GOBLIN), F(GOBLIN)),
    WAVE(F(GOBLIN), F(ARCHER), F(SKELETON)),
    WAVE(F(SKELETON), F(SKELETON), F(DARKMAGE)),
    WAVE(F(OGRE), F(ARCHER), F(DARKMAGE)),
    WAVE(F(DRAGON), F(SKELETON), F(SKELETON))
};

#endif
