/* Rec_D_80082E80: record class from the struct census (tools/gen_records.py).
 * Provenance: global:D_800848F8; 377 functions (dungeon 357, town 26); span 0xA9.
 * Rooted at: D_80082E80 (2), D_8008148C (1)
 * Reached as a parameter in: func_80172258:arg2 (2), func_80172620:arg2 (2), func_80172288:arg2 (2), func_80172CC0:arg2 (2), func_80172290:arg2 (2), func_801749A8:arg3 (2), +363 more
 * Every view here is one some function reads the offset with; member names are offsets
 * until evidence names them.  Regenerate, never hand-edit: the census is the source. */
#ifndef REC_D_80082E80_H
#define REC_D_80082E80_H

#include "common.h"
                          /* M2C_UNK* views: rows that never needed the compat header still compile */

typedef struct Rec_D_80082E80 {
    s32 unk_00;
    u8 pad_04[0x2];
    s16 unk_06;   /* read as s16 by 5, u16 by 1 */
    s32 unk_08;
    u8 pad_0C[0x4];
    s16 unk_10;   /* read as s16 by 4, u16 by 2 */
    u8 pad_12[0x1]; u8 unk_13;
    u8 pad_14[0x4];
    u16 unk_18;
    s16 unk_1A;
    s32 unk_1C;
    u8 pad_20[0x4];
    u8 unk_24;
    u8 unk_25;
    s8 unk_26;   /* read as s8 by 15, u8 by 1 */
    u8 pad_27[0x1];
    u8 pad_28[0x2]; u16 unk_2A;
    u8 *unk_2C;
    u8 pad_30[0x13];
    u8 unk_43;
    s8 unk_44;
    u8 pad_45[0x1B];
    void *unk_60;
    u8 pad_64[0x6];
    u16 unk_6A;
    u8 pad_6C[0x1];
    s8 unk_6D;
    u8 pad_6E[0x1A];
    s16 unk_88;   /* read as s16 by 1, u16 by 2 */
    u16 unk_8A;
    u8 pad_8C[0x1C];
    u8 unk_A8;
} Rec_D_80082E80;

#endif
