/* Stand-in declarations for the Psy-Q SDK library libpress. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBPRESS_H
#define SDK_LIBPRESS_H

#include "common.h"

/* Decoder environment: the luma and chroma quantisation tables in zig-zag order and the IDCT coefficients
 * (256 bytes; copy_decoder_tables_to_buffer reads the three out of the decoder tables, copy_decoder_blocks_to_globals
 * writes the two quantisation tables back). */
typedef struct DECDCTENV {
    u8 iq_y[64];
    u8 iq_c[64];
    s16 dct[64];
} DECDCTENV;

#endif
