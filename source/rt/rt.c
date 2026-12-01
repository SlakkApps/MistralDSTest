#include "rt.h"
#include "../common.h"

u32rt __aeabi_uidiv(u32rt num, u32rt den)
{
    u32rt q = 0, d;
    if (den == 0) return 0;
    if (num < den) return 0;
    d = den;
    while (d < num && !(d & 0x80000000u)) d <<= 1;
    while (num >= den) {
        if (num >= d) { num -= d; q |= 1; }
        if (d == den) break;
        d >>= 1;
        q <<= 1;
    }
    return q;
}

s32rt __aeabi_idiv(s32rt num, s32rt den)
{
    s32rt neg = 0;
    u32rt n, d, q;
    if (den == 0) return 0;
    if (num < 0) { neg = !neg; n = (u32rt)(-(num + 1)) + 1u; }
    else n = (u32rt)num;
    if (den < 0) { neg = !neg; d = (u32rt)(-(den + 1)) + 1u; }
    else d = (u32rt)den;
    q = __aeabi_uidiv(n, d);
    return neg ? -(s32rt)q : (s32rt)q;
}

idivret __aeabi_idivmod(s32rt num, s32rt den)
{
    idivret r;
    r.quot = __aeabi_idiv(num, den);
    r.rem = num - r.quot * den;
    return r;
}

uidivret __aeabi_uidivmod(u32rt num, u32rt den)
{
    uidivret r;
    r.quot = __aeabi_uidiv(num, den);
    r.rem = num - r.quot * den;
    return r;
}

void* memset(void* dst, int c, unsigned n)
{
    unsigned char* d = (unsigned char*)dst;
    while (n--) *d++ = (unsigned char)c;
    return dst;
}

void* memcpy(void* dst, const void* src, unsigned n)
{
    unsigned char* d = (unsigned char*)dst;
    const unsigned char* srcb = (const unsigned char*)src;
    while (n--) *d++ = *srcb++;
    return dst;
}
