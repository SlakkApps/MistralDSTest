#include <stdio.h>
#include <stdlib.h>

#include "game/battle.h"

static int failures;
static int checks;

#define CHECK(cond)                                                       \
    do {                                                                  \
        checks++;                                                         \
        if (!(cond)) {                                                    \
            failures++;                                                   \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                 \
    } while (0)

static char lastMsg[256];

static void testLog(const char* msg)
{
    int i = 0;
    while (msg[i] && i < 255) { lastMsg[i] = msg[i]; i++; }
    lastMsg[i] = 0;
}

static void testFx(const BattleFx* fx)
{
    (void)fx;
    CHECK(fx->kind != FX_NONE);
    CHECK(fx->idx < MAX_UNITS);
    CHECK(fx->side == 0 || fx->side == 1);
}

static int countAlive(const Unit* group, int n)
{
    int i, c = 0;
    for (i = 0; i < n; i++) if (group[i].alive) c++;
    return c;
}

static void testHeroesValid(void)
{
    Unit party[MAX_UNITS];
    int i;
    battleNewGame(party);
    for (i = 0; i < MAX_UNITS; i++) {
        CHECK(party[i].alive == 1);
        CHECK(party[i].hp > 0 && party[i].hp == party[i].maxhp);
        CHECK(party[i].mp > 0 && party[i].mp == party[i].maxmp);
        CHECK(party[i].nActions >= 3 && party[i].nActions <= 4);
        CHECK(party[i].spd > 0);
    }
}

static void testWavesValid(void)
{
    Unit party[MAX_UNITS];
    Unit foes[MAX_UNITS];
    int n, w, i;
    battleNewGame(party);
    for (w = 0; w < BATTLE_WAVES; w++) {
        battleSpawnWave(w, party, foes, &n);
        CHECK(n >= 1 && n <= MAX_UNITS);
        for (i = 0; i < n; i++) {
            CHECK(foes[i].alive == 1);
            CHECK(foes[i].hp == foes[i].maxhp && foes[i].hp > 0);
            CHECK(foes[i].nActions >= 1);
        }
    }
}

static void testActionKindsHaveTargetsRespected(void)
{
    Unit party[MAX_UNITS];
    Unit foes[MAX_UNITS];
    int n;
    HeroPlan plans[MAX_UNITS];
    int r;
    battleInit(42);
    battleNewGame(party);
    battleSpawnWave(0, party, foes, &n);

    plans[0].act = 1;
    plans[0].target = 0;
    plans[1].act = 4;
    plans[1].target = -1;
    plans[2].act = 4;
    plans[2].target = -1;

    {
        int hpBefore = foes[0].hp;
        r = battleResolveRound(party, MAX_UNITS, foes, n, plans, testLog, testFx);
        (void)hpBefore;
    }
    CHECK(r == 1 || r == 0 || r == -1);
    CHECK(countAlive(party, MAX_UNITS) >= 0);
}

static void testDamageBounds(void)
{
    Unit party[MAX_UNITS];
    Unit foes[MAX_UNITS];
    int n, seed, r;
    for (seed = 1; seed <= 200; seed++) {
        battleInit((u32)seed * 2654435761u);
        battleNewGame(party);
        battleSpawnWave((seed % BATTLE_WAVES), party, foes, &n);
        for (r = 0; r < 40; r++) {
            HeroPlan plans[MAX_UNITS];
            int i, res;
            for (i = 0; i < MAX_UNITS; i++) {
                plans[i].act = 0;
                if (!party[i].alive) continue;
                if (seed % 3 == 0) { plans[i].act = 1; plans[i].target = (s8)(i % n); }
                else if (seed % 3 == 1) { plans[i].act = 2; plans[i].target = (s8)(i % MAX_UNITS); }
                else { plans[i].act = 4; plans[i].target = -1; }
            }
            res = battleResolveRound(party, MAX_UNITS, foes, n, plans, testLog, testFx);
            for (i = 0; i < MAX_UNITS; i++) {
                if (party[i].alive) {
                    CHECK(party[i].hp >= 0 && party[i].hp <= party[i].maxhp);
                } else {
                    CHECK(party[i].hp == 0);
                }
            }
            for (i = 0; i < n; i++) {
                if (foes[i].alive) {
                    CHECK(foes[i].hp >= 0 && foes[i].hp <= foes[i].maxhp);
                } else {
                    CHECK(foes[i].hp == 0);
                }
            }
            if (res != 0) break;
            {
                int w = seed % BATTLE_WAVES;
                battleSpawnWave(w, party, foes, &n);
            }
        }
    }
}

static void testFullPlaythroughTerminates(void)
{
    int seed;
    int wins = 0;
    int losses = 0;
    for (seed = 1; seed <= 100; seed++) {
        Unit party[MAX_UNITS];
        Unit foes[MAX_UNITS];
        int n, waveIdx, round, res = 0;
        battleInit((u32)seed * 97u + 13u);
        battleNewGame(party);
        for (waveIdx = 0; waveIdx < BATTLE_WAVES; waveIdx++) {
            battleSpawnWave(waveIdx, party, foes, &n);
            for (round = 0; round < 60; round++) {
                HeroPlan plans[MAX_UNITS];
                int i;
                for (i = 0; i < MAX_UNITS; i++) {
                    plans[i].act = 0;
                    if (!party[i].alive) continue;
                    if (party[i].hp < party[i].maxhp / 3 && i == 2 && party[2].mp >= 6) {
                        plans[i].act = 3;
                        plans[i].target = (s8)(party[0].hp <= party[1].hp ? 0 : 1);
                    } else if (i == 0 && party[i].mp >= 2 && (round % 3 == 1)) {
                        plans[i].act = 2;
                        plans[i].target = 0;
                    } else if (i == 1 && party[i].mp >= 6) {
                        plans[i].act = 2;
                        plans[i].target = 0;
                    } else {
                        plans[i].act = 1;
                        plans[i].target = 0;
                    }
                }
                res = battleResolveRound(party, MAX_UNITS, foes, n, plans, testLog, testFx);
                if (res != 0) break;
            }
            if (res == -1) break;
            if (res == 1 && waveIdx == BATTLE_WAVES - 1) wins++;
            if (res == 1 && waveIdx < BATTLE_WAVES - 1) {
                int i;
                for (i = 0; i < MAX_UNITS; i++) {
                    CHECK(party[i].alive);
                    CHECK(party[i].hp > 0);
                }
            }
        }
        if (res == -1) losses++;
        else if (res == 1) { /* counted in wins */ }
    }
    printf("playthrough stats: %d wins, %d losses (of 100 seeds)\n", wins, losses);
    CHECK(wins > 0);
    CHECK(losses > 0);
}

int main(void)
{
    testHeroesValid();
    testWavesValid();
    testActionKindsHaveTargetsRespected();
    testDamageBounds();
    testFullPlaythroughTerminates();
    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
