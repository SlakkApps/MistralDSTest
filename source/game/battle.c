#include "battle.h"
#include "data.h"

static u32 rngState;

void battleInit(u32 seed)
{
    rngState = seed ? seed : 0x1A2B3C4Du;
}

u32 battleRand(void)
{
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return rngState;
}

static int calcDamage(int baseTimes100, int defStat, int critPct, u32 r)
{
    int base = baseTimes100 / 100;
    int dmg = base * (int)(85 + (r % 31)) / 100;
    if (critPct > 0 && (int)((r >> 8) % 100u) < critPct) dmg = dmg * 13 / 8;
    dmg -= defStat * 3 / 4;
    if (dmg < 1) dmg = 1;
    return dmg;
}

void battleNewGame(Unit* partyOut)
{
    int i;
    for (i = 0; i < MAX_UNITS; i++) {
        const UnitSpec* spec = &HERO_SPECS[i];
        Unit* u = &partyOut[i];
        u->spec = spec;
        u->name = spec->name;
        u->maxhp = spec->maxhp; u->hp = spec->hp;
        u->maxmp = spec->maxmp; u->mp = spec->mp;
        u->atk = spec->atk; u->def = spec->def; u->spd = spec->spd;
        u->actions = spec->actions; u->nActions = spec->nActions;
        u->ai = spec->ai;
        u->sprite = (u8)i;
        u->alive = 1; u->guarding = 0; u->stunned = 0; u->enraged = 0; u->defBonus = 0;
    }
}

void battleSpawnWave(int wave, Unit* party, Unit* foesOut, int* foeCountOut)
{
    const WaveDef* w;
    int i;
    for (i = 0; i < MAX_UNITS; i++) {
        Unit* h = &party[i];
        h->guarding = 0; h->stunned = 0; h->defBonus = 0;
        if (!h->alive) {
            h->alive = 1;
            h->hp = (h->maxhp * 40) / 100;
            if (h->hp < 5) h->hp = 5;
        } else {
            h->hp += (h->maxhp * 25) / 100;
            if (h->hp > h->maxhp) h->hp = h->maxhp;
        }
        h->mp += 7;
        if (h->mp > h->maxmp) h->mp = h->maxmp;
    }
    w = &WAVES[wave];
    for (i = 0; i < w->count; i++) {
        const UnitSpec* spec = w->foes[i].spec;
        Unit* f = &foesOut[i];
        f->spec = spec;
        f->name = spec->name;
        f->maxhp = spec->maxhp; f->hp = spec->hp;
        f->maxmp = 0; f->mp = 0;
        f->atk = spec->atk; f->def = spec->def; f->spd = spec->spd;
        f->actions = spec->actions; f->nActions = spec->nActions;
        f->ai = spec->ai;
        f->sprite = w->foes[i].sprite;
        f->alive = 1; f->guarding = 0; f->stunned = 0; f->enraged = 0; f->defBonus = 0;
    }
    *foeCountOut = w->count;
}

static char msgbuf[112];

static void append(char** p, const char* s)
{
    while (*s) *(*p)++ = *s++;
    **p = 0;
}

static const char* cat3(const char* a, const char* b, const char* c)
{
    char* p = msgbuf;
    append(&p, a); append(&p, b); append(&p, c);
    return msgbuf;
}

static int livingCount(const Unit* group, int n)
{
    int i, c = 0;
    for (i = 0; i < n; i++) if (group[i].alive) c++;
    return c;
}

static int pickLivingTarget(const Unit* group, int n)
{
    int idx = (int)(battleRand() % (u32)n);
    int tries = 0;
    while (!group[idx].alive && tries < n) { idx = (idx + 1) % n; tries++; }
    return group[idx].alive ? idx : -1;
}

static void fxSend(FxFn fx, u8 side, u8 idx, u8 kind, s16 amount)
{
    BattleFx f;
    if (!fx) return;
    f.side = side; f.idx = idx; f.kind = kind; f.amount = amount;
    fx(&f);
}

static void applyDamage(Unit* party, int partyCount, Unit* foes,
                        Unit* target, int dmg, LogFn log, FxFn fx)
{
    u8 side;
    u8 idx;

    if (target->guarding) dmg = (dmg + 1) / 2;
    if (dmg < 1) dmg = 1;
    target->hp -= (s16)dmg;

    if (target >= party && target < party + partyCount) {
        side = 1; idx = (u8)(target - party);
    } else {
        side = 0; idx = (u8)(target - foes);
    }

    if (target->hp <= 0) {
        target->hp = 0;
        target->alive = 0;
        log(cat3(target->name, " falls!", ""));
        fxSend(fx, side, idx, FX_DIE, (s16)dmg);
    } else {
        fxSend(fx, side, idx, FX_DMG, (s16)dmg);
    }
}

static void spendMp(Unit* u, const ActionDef* a)
{
    if (a->cost > 0) {
        u->mp -= (s16)a->cost;
        if (u->mp < 0) u->mp = 0;
    }
}

static void doStun(Unit* target, int chance, const char* attackerName, LogFn log, FxFn fx,
                   Unit* party, int partyCount, Unit* foes)
{
    u8 side;
    u8 idx;
    if (!target->alive) return;
    if ((int)(battleRand() % 100u) >= chance) return;
    target->stunned = 1;
    log(cat3(target->name, " is stunned by ", attackerName));
    if (target >= party && target < party + partyCount) { side = 1; idx = (u8)(target - party); }
    else { side = 0; idx = (u8)(target - foes); }
    fxSend(fx, side, idx, FX_STUN, 0);
}

int battleResolveRound(Unit* party, int partyCount, Unit* foes, int foeCount,
                       HeroPlan* plans, LogFn log, FxFn fx)
{
    typedef struct { Unit* u; u8 side; u8 idx; u8 act; s8 target; } OrderEntry;
    OrderEntry order[MAX_UNITS * 2];
    int nOrder = 0;
    int i, j, k;

    for (i = 0; i < partyCount; i++) {
        if (!party[i].alive || plans[i].act == 0) continue;
        order[nOrder].u = &party[i];
        order[nOrder].side = 1;
        order[nOrder].idx = (u8)i;
        order[nOrder].act = plans[i].act;
        order[nOrder].target = plans[i].target;
        nOrder++;
    }
    for (i = 0; i < foeCount; i++) {
        const ActionDef* a;
        if (!foes[i].alive) continue;
        switch (foes[i].ai) {
        case AI_CASTER:
            a = &foes[i].actions[(battleRand() % 100u) < 60 ? 0 : 1];
            break;
        case AI_BOSS: {
            u32 r = battleRand() % 100u;
            if (foes[i].enraged) r %= 85u;
            a = &foes[i].actions[r < 50 ? 0 : (r < 85 ? 1 : 2)];
            break;
        }
        default:
            a = &foes[i].actions[0];
            break;
        }
        order[nOrder].u = &foes[i];
        order[nOrder].side = 0;
        order[nOrder].idx = (u8)i;
        order[nOrder].act = (u8)(a - foes[i].actions);
        order[nOrder].target = -1;
        nOrder++;
    }

    for (i = 1; i < nOrder; i++) {
        OrderEntry key = order[i];
        j = i - 1;
        while (j >= 0 && order[j].u->spd < key.u->spd) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = key;
    }

    for (i = 0; i < nOrder; i++) {
        Unit* actor = order[i].u;
        const ActionDef* a = &actor->actions[order[i].act];

        if (!actor->alive) continue;

        if (actor->stunned) {
            actor->stunned = 0;
            log(cat3(actor->name, " is stunned and loses the turn!", ""));
            fxSend(fx, order[i].side, order[i].idx, FX_STUN, 0);
            continue;
        }

        if (a->cost > 0 && actor->mp < (s16)a->cost) {
            actor->guarding = 1;
            log(cat3(actor->name, " is exhausted and guards.", ""));
            continue;
        }

        if (order[i].side == 0) {
            if (actor->ai == AI_BOSS && !actor->enraged && actor->hp * 5 <= actor->maxhp * 2) {
                actor->enraged = 1;
                actor->atk += 2;
                log(cat3(actor->name, " is ENRAGED! Attack rises!", ""));
                fxSend(fx, 0, order[i].idx, FX_ROAR, 0);
                continue;
            }
            switch (a->target) {
            case TGT_ALL_FOES:
                if (livingCount(party, partyCount) == 0) break;
                log(cat3(actor->name, " unleashes ", a->name));
                fxSend(fx, 0, order[i].idx, FX_ROAR, (s16)a->sfx);
                for (j = 0; j < partyCount; j++) {
                    if (!party[j].alive) continue;
                    applyDamage(party, partyCount, foes, &party[j],
                                calcDamage((int)a->power, party[j].def + party[j].defBonus, 0, battleRand()),
                                log, fx);
                }
                break;
            case TGT_SELF:
                if (a->kind == KIND_ROAR) {
                    actor->atk += 3;
                    log(cat3(actor->name, " roars with fury! Attack rises!", ""));
                    fxSend(fx, 0, order[i].idx, FX_ROAR, 0);
                }
                break;
            default: {
                int ti = pickLivingTarget(party, partyCount);
                Unit* target;
                if (ti < 0) break;
                target = &party[ti];
                if (a->kind == KIND_SPELL) {
                    log(cat3(actor->name, " casts ", a->name));
                    applyDamage(party, partyCount, foes, target,
                                calcDamage((int)a->power, target->def + target->defBonus, 0, battleRand()),
                                log, fx);
                } else {
                    log(cat3(actor->name, " attacks with ", a->name));
                    applyDamage(party, partyCount, foes, target,
                                calcDamage((int)a->power * actor->atk / 100, target->def + target->defBonus, a->crit, battleRand()),
                                log, fx);
                }
                break;
            }
            }
        } else {
            switch (a->target) {
            case TGT_FOE: {
                Unit* target;
                int ti = order[i].target;
                if (ti < 0 || ti >= foeCount || !foes[ti].alive) {
                    ti = pickLivingTarget(foes, foeCount);
                    if (ti < 0) break;
                }
                target = &foes[ti];
                log(cat3(actor->name, " strikes ", target->name));
                applyDamage(party, partyCount, foes, target,
                            calcDamage((int)a->power * actor->atk / 100, target->def + target->defBonus, a->crit, battleRand()),
                            log, fx);
                if (a->stunChance > 0) {
                    doStun(target, a->stunChance, actor->name, log, fx, party, partyCount, foes);
                }
                break;
            }
            case TGT_ALL_FOES: {
                if (livingCount(foes, foeCount) == 0) break;
                log(cat3(actor->name, " casts ", a->name));
                for (j = 0; j < foeCount; j++) {
                    if (!foes[j].alive) continue;
                    applyDamage(party, partyCount, foes, &foes[j],
                                calcDamage((int)a->power, foes[j].def + foes[j].defBonus, 0, battleRand()),
                                log, fx);
                }
                break;
            }
            case TGT_CHAIN: {
                int t1, t2;
                if (livingCount(foes, foeCount) == 0) break;
                log(cat3(actor->name, " casts ", a->name));
                t1 = pickLivingTarget(foes, foeCount);
                if (t1 >= 0) {
                    applyDamage(party, partyCount, foes, &foes[t1],
                                calcDamage((int)a->power, foes[t1].def + foes[t1].defBonus, 0, battleRand()),
                                log, fx);
                }
                if (livingCount(foes, foeCount) > 1) {
                    t2 = pickLivingTarget(foes, foeCount);
                    if (t2 >= 0 && foes[t2].alive) {
                        applyDamage(party, partyCount, foes, &foes[t2],
                                    calcDamage((int)a->power, foes[t2].def + foes[t2].defBonus, 0, battleRand()),
                                    log, fx);
                    }
                }
                break;
            }
            case TGT_ALLY: {
                Unit* ally;
                int ti = order[i].target;
                int amt;
                if (ti < 0 || ti >= partyCount) ti = 0;
                ally = &party[ti];
                if (!ally->alive && livingCount(party, partyCount) == 1) {
                    ally = actor;
                }
                amt = (int)a->power * (int)(85 + (battleRand() % 31)) / 100;
                if (!ally->alive) log(cat3(actor->name, " revives ", ally->name));
                else log(cat3(actor->name, " mends ", ally->name));
                if (!ally->alive) {
                    ally->alive = 1;
                    ally->hp = 0;
                }
                ally->hp += (s16)amt;
                if (ally->hp > ally->maxhp) ally->hp = ally->maxhp;
                fxSend(fx, 1, (u8)(ally - party), FX_HEAL, (s16)amt);
                break;
            }
            case TGT_SELF:
            default:
                if (a->kind == KIND_GUARD) {
                    actor->guarding = 1;
                    log(cat3(actor->name, " takes a defensive stance.", ""));
                } else if (a->kind == KIND_WALL) {
                    log(cat3(actor->name, " raises an Iron Wall!", ""));
                    for (k = 0; k < partyCount; k++) if (party[k].alive) party[k].defBonus = 8;
                    fxSend(fx, 1, order[i].idx, FX_WALL, 0);
                } else {
                    log(cat3(actor->name, " uses ", a->name));
                }
                break;
            }
            spendMp(actor, a);
        }
    }

    for (i = 0; i < partyCount; i++) {
        if (!party[i].alive) continue;
        party[i].mp += 1;
        if (party[i].guarding) {
            party[i].mp += 2;
            party[i].hp += 3;
            if (party[i].hp > party[i].maxhp) party[i].hp = party[i].maxhp;
        }
        if (party[i].mp > party[i].maxmp) party[i].mp = party[i].maxmp;
        party[i].guarding = 0;
        party[i].defBonus = 0;
    }

    if (livingCount(foes, foeCount) == 0) return 1;
    if (livingCount(party, partyCount) == 0) return -1;
    return 0;
}
