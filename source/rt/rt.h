#ifndef AETHER_RT_H
#define AETHER_RT_H

typedef signed int   s32rt;
typedef unsigned int u32rt;

s32rt __aeabi_idiv(s32rt num, s32rt den);
u32rt __aeabi_uidiv(u32rt num, u32rt den);

typedef struct { s32rt quot, rem; } idivret;
typedef struct { u32rt quot, rem; } uidivret;

idivret __aeabi_idivmod(s32rt num, s32rt den);
uidivret __aeabi_uidivmod(u32rt num, u32rt den);

void* memset(void* dst, int c, unsigned n);
void* memcpy(void* dst, const void* src, unsigned n);

#endif
