/* Rec_D_80083460: record class from the struct census (tools/gen_records.py).
 * Provenance: global:g_dungeon_status; 5 functions (dungeon 5); span 0x10.
 * Rooted at: g_dungeon_status (5)
 * Every view here is one some function reads the offset with; member names are offsets
 * until evidence names them.  Regenerate, never hand-edit: the census is the source. */
#ifndef REC_D_80083460_H
#define REC_D_80083460_H

#include "common.h"

typedef struct Rec_D_80083460 {
    s16 unk_00;
    u8 pad_02[0x8];
    s16 unk_0A;
    s32 unk_0C;
} Rec_D_80083460;

#endif
