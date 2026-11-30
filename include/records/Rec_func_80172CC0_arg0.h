/* Rec_func_80172CC0_arg0: record class from the struct census (tools/gen_records.py).
 * Provenance: param:dungeon:func_80172CC0:arg0; 3 functions (dungeon 3); span 0xAA.
 * Reached as a parameter in: func_80172CC0:arg0 (2), func_80173678:arg0 (1)
 * Every view here is one some function reads the offset with; member names are offsets
 * until evidence names them.  Regenerate, never hand-edit: the census is the source. */
#ifndef REC_FUNC_80172CC0_ARG0_H
#define REC_FUNC_80172CC0_ARG0_H

#include "common.h"

typedef struct Rec_func_80172CC0_arg0 {
    u8 pad_00[0x8C];
    union { void * as_pv; s32 as_s32; } unk_8C;   /* read as void * by 1, s32 by 1 */
    u8 pad_90[0x8];
    u16 unk_98;
    u8 pad_9A[0xE];
    u16 unk_A8;
} Rec_func_80172CC0_arg0;

#endif
