/* Stand-in declarations for the Psy-Q SDK library libpress. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBPRESS_H
#define SDK_LIBPRESS_H

#include "common.h"

/* Decoder environment: the luma and chroma quantisation tables in zig-zag order and the IDCT coefficients
 * (256 bytes; DecDCTGetEnv reads the three out of the decoder tables, DecDCTPutEnv writes the two quantisation
 * tables back). */
typedef struct DECDCTENV {
    u8 iq_y[64];
    u8 iq_c[64];
    s16 dct[64];
} DECDCTENV;

void DecDCTReset(s32 mode);
void DecDCTin(u32 *run_lengths, s32 mode);
void DecDCTout(u32 *pixels, s32 words);
s32 DecDCToutCallback(void (*callback)(void));
s32 DecDCTvlc(u32 *frame, u32 *run_lengths);

#endif
