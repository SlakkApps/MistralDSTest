#ifndef AETHER_COMMON_H
#define AETHER_COMMON_H

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;
typedef signed char    s8;
typedef signed short   s16;
typedef signed int     s32;
typedef volatile u8    vu8;
typedef volatile u16   vu16;
typedef volatile u32   vu32;

#define IPC_BASE 0x027FF000

typedef struct {
    u32 magic;
    u16 keysDown;
    u16 stylus;
    u16 px;
    u16 py;
    vu8 sfxRequest;
    u8  arm7Alive;
} Ipc;

#define IPC_MAGIC 0x41455448u

#define SFX_NONE    0
#define SFX_SELECT  1
#define SFX_HIT     2
#define SFX_SLASH   3
#define SFX_FIRE    4
#define SFX_ZAP     5
#define SFX_HEAL    6
#define SFX_VICTORY 7
#define SFX_DEFEAT  8
#define SFX_STUN    9

static inline Ipc* ipc(void) { return (Ipc*)IPC_BASE; }

#endif
