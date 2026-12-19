#ifndef DUNGEON_OVL_16B08_F6A8_H
#define DUNGEON_OVL_16B08_F6A8_H
#include "common.h"
#include "shared/scratchpad.h"
#include "sdk/libgte.h"
typedef struct ovl_16b08_f6a8_7FFEF6A8_S_7FFEF6A8_0 {
    u8 pad_00[0x6C];
    /* UNION: check_scratch_quad_half_turn_gaps tests the +0x6C vector word of poly for zero, then passes the
     * high and low halves of that same word to ratan2. Byte trial: a plain s32 with the high half read as >>
     * 16 compiles differently (lw and sra in place of lh). */
    union { struct { s32 v; } ovl_16b08_f6a8_7FFEF6A8_at00; struct { u8 pad[0x2]; s16 v; } ovl_16b08_f6a8_7FFEF6A8_at02; } ovl_16b08_f6a8_7FFEF6A8_unk_6C;   
    /* UNION: check_scratch_quad_half_turn_gaps tests the +0x70 vector word of poly for zero, then passes the
     * high and low halves of that same word to ratan2. Byte trial: a plain s32 with the high half read as >>
     * 16 compiles differently (lw and sra in place of lh). */
    union { struct { s32 v; } ovl_16b08_f6a8_7FFEF6A8_at00; struct { u8 pad[0x2]; s16 v; } ovl_16b08_f6a8_7FFEF6A8_at02; } ovl_16b08_f6a8_7FFEF6A8_unk_70;   
    /* UNION: check_scratch_quad_half_turn_gaps tests the +0x74 vector word of poly for zero, then passes the
     * high and low halves of that same word to ratan2. Byte trial: a plain s32 with the high half read as >>
     * 16 compiles differently (lw and sra in place of lh). */
    union { struct { s32 v; } ovl_16b08_f6a8_7FFEF6A8_at00; struct { u8 pad[0x2]; s16 v; } ovl_16b08_f6a8_7FFEF6A8_at02; } ovl_16b08_f6a8_7FFEF6A8_unk_74;   
    /* UNION: check_scratch_quad_half_turn_gaps tests the +0x78 vector word of poly for zero, then passes the
     * high and low halves of that same word to ratan2. Byte trial: a plain s32 with the high half read as >>
     * 16 compiles differently (lw and sra in place of lh). */
    union { struct { s32 v; } ovl_16b08_f6a8_7FFEF6A8_at00; struct { u8 pad[0x2]; s16 v; } ovl_16b08_f6a8_7FFEF6A8_at02; } ovl_16b08_f6a8_7FFEF6A8_unk_78;   
    ScratchQuadTurnOutput turn;
} ovl_16b08_f6a8_7FFEF6A8_S_7FFEF6A8_0;
s32 check_scratch_quad_half_turn_gaps(ovl_16b08_f6a8_7FFEF6A8_S_7FFEF6A8_0 *poly);
#endif
