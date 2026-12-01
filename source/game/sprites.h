#ifndef AETHER_SPRITES_H
#define AETHER_SPRITES_H

#include "../common.h"

typedef struct {
    const char* rows[16];
    const u16 pal[8];
} Art;

static const Art ART_KNIGHT = {
    {
        "......DD........",
        ".....DDD........",
        "....FFFFFF......",
        "...FAAAAAAF.....",
        "...FAFFFFAF.....",
        "...FAAAAAAF.....",
        "....FAAAAF......",
        "..CFAAAAAFC.....",
        "..FAAAAAAAAF.E..",
        "..F.ACCCAF..E...",
        "....AAAAA...E...",
        "....AAAAA...E...",
        "....FAAAF...C...",
        "....FA.AF.......",
        "...FF...FF......",
        "..FF.....FF....."
    },
    { RGB15(25,26,28), RGB15(13,14,17), RGB15(30,25,8), RGB15(29,4,5), RGB15(31,31,31), RGB15(2,2,4), RGB15(8,10,20), 0 }
};

static const Art ART_WIZARD = {
    {
        "......PP........",
        ".....PPPP.......",
        "....PPPPPP......",
        "...PPPPPPPP.....",
        ".....HEEH.......",
        ".....HEEH.......",
        "......HH........",
        "....PPPPPP...O..",
        "...PPPPPPPP..W..",
        "...PPPPPPPP..W..",
        "....PPPPPP...O..",
        "....PPPPPP......",
        "....PP..PP......",
        "....PP..PP......",
        "...PP....PP.....",
        "................"
    },
    { RGB15(12,6,22), RGB15(7,3,15), RGB15(30,28,26), RGB15(8,5,4), 0, RGB15(31,16,2), 0, RGB15(31,27,4) }
};

static const Art ART_SORCERER = {
    {
        ".......YY.......",
        "......YYY.......",
        "....PPPPPP......",
        "...PPPPPPPP.....",
        ".....HEEH.......",
        ".....HEEH.......",
        "......HH........",
        "....PPPPPP......",
        "...PPPPPPPP..B..",
        "...PPPPPPPP..B..",
        "....PPPPPP...B..",
        "....PPPPPP...W..",
        "....PP..PP..W...",
        "....PP..PP..W...",
        "...BB....BB.W...",
        "...........W...."
    },
    { RGB15(18,10,28), RGB15(10,5,18), RGB15(30,28,26), RGB15(8,5,4), 0, RGB15(31,27,4), RGB15(9,14,31), RGB15(28,28,31) }
};

static const Art ART_GOBLIN = {
    {
        "................",
        "......GG........",
        ".....GGGG.......",
        "....GGGGGG......",
        "....GRRGRRG.....",
        "....GGGGGG......",
        ".....GMGG.......",
        "......GG........",
        "...T.GGGG.T.....",
        "..T..RRRR..T....",
        "..T..RRRR..T....",
        "....RRRRRR......",
        "....RR..RR......",
        "....RR..RR......",
        "...TT....TT.....",
        "................"
    },
    { RGB15(6,26,8), RGB15(3,17,5), RGB15(28,3,3), RGB15(24,20,4), 0, RGB15(11,8,4), 0, 0 }
};

static const Art ART_ARCHER = {
    {
        "................",
        "......GG........",
        ".....GGGG.......",
        "....GGGGGG......",
        "....GYYGYG......",
        "....GGGGGG......",
        ".....GMGG.......",
        "......GG........",
        "....GGGGGG..W...",
        "..T.GGGGGG.W....",
        "..T..RRRR.W.....",
        "....RRRRRR......",
        "....RR..RR......",
        "....RR..RR......",
        "...TT....TT.....",
        "................"
    },
    { RGB15(6,26,8), RGB15(3,17,5), RGB15(31,31,10), RGB15(24,20,4), 0, RGB15(11,8,4), RGB15(31,31,31), RGB15(9,9,11) }
};

static const Art ART_SKELETON = {
    {
        "................",
        ".....WWWW.......",
        "....WWWWWW......",
        "....WOWWOW......",
        "....WWWWWW......",
        ".....WMWM.......",
        "......WW........",
        "...W.WWWW.W.....",
        "..W..W..W..W....",
        "..W..W..W..W....",
        "..WW.WWWW.WW....",
        ".....W..W.......",
        ".....WWWW.......",
        ".....W..W.......",
        ".....W..W.......",
        "....WW..WW......"
    },
    { RGB15(28,28,26), RGB15(14,14,15), RGB15(2,2,3), 0, 0, 0, 0, 0 }
};

static const Art ART_DARKMAGE = {
    {
        "................",
        ".....KKKK.......",
        "....KKKKKK......",
        "....KKKKKK......",
        "....KPKKPK......",
        "....KKKKKK......",
        ".....KKKK.......",
        "....KKKKKK......",
        "...KKKKKKKK.P...",
        "...KKKKKKKK.P...",
        "...KKKKKKKK.W...",
        "....KKKKKK...W..",
        "....KK..KK...W..",
        "....KK..KK..W...",
        "...KK....KK.....",
        "................"
    },
    { RGB15(6,5,12), RGB15(3,2,6), RGB15(20,8,30), 0, 0, RGB15(31,31,31), 0, 0 }
};

static const Art ART_OGRE = {
    {
        "................",
        "....GGGGGGG.....",
        "...GGGGGGGGG....",
        "...GWGGGGGWG....",
        "...GGGGGGGGG....",
        "...GGMMMMMGG....",
        "....GGGGGGG.....",
        "..GGGGGGGGGGG...",
        ".GGG.GGGGG.GGG..",
        ".GG..GGGGG..GG..",
        ".GG..BBBBB..GG..",
        ".GG..BBBBB..GG..",
        ".TT..BB.BB..TT..",
        ".....BB.BB......",
        "....TT...TT.....",
        "...TTT...TTT...."
    },
    { RGB15(8,24,10), RGB15(4,14,6), RGB15(28,28,28), RGB15(12,9,4), RGB15(11,8,4), 0, 0, 0 }
};

static const Art ART_DRAGON = {
    {
        "..W.........W...",
        ".WWW.......WWW..",
        ".WWW...RR..WWW..",
        "..WWW.RRRR.WWW..",
        "..WWWRRYRRWWW...",
        "...WWRRRRRRW....",
        "....RRYRRRRR....",
        "....RRRRRRRR....",
        "...RRGGGGGGRR...",
        "...RRGGGGGGRR...",
        "....GGGGGGGG....",
        "....GGG..GGG....",
        "...YGG....GGY...",
        "..YY..Y..Y..YY..",
        ".YY....YY....YY.",
        "................"
    },
    { RGB15(27,4,4), RGB15(19,2,3), RGB15(31,27,6), RGB15(9,25,10), RGB15(5,17,6), 0, 0, 0 }
};

static const Art* const heroArtList[3] = { &ART_KNIGHT, &ART_WIZARD, &ART_SORCERER };
static const Art* const foeArtList[6] = { &ART_GOBLIN, &ART_ARCHER, &ART_SKELETON, &ART_DARKMAGE, &ART_OGRE, &ART_DRAGON };

#endif
