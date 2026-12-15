// Host replacement for universal/source/tonccpy/tonccpy.c, which casts
// pointers to u32 and so cannot run on a 64-bit host.
#include "common/tonccpy.h"
void tonccpy(void *dst, const void *src, uint size) { memmove(dst, src, size); }
void __toncset(void *dst, u32 fill, uint size) {
	u8 *d = (u8 *)dst;
	for (uint i = 0; i < size; i++) d[i] = (u8)(fill >> (8 * (i & 3)));
}
