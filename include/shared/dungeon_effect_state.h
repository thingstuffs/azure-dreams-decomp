#ifndef SHARED_DUNGEON_EFFECT_STATE_H
#define SHARED_DUNGEON_EFFECT_STATE_H

#include "common.h"
#include "shared/entity.h"

/* The shared 0x98-byte dungeon effect body. Named union views retain each access width. */
typedef struct B22_81893474_EffectState {
    union { ActorRecord *actor; void *address; } owner; /* +0x00: borrowed owner, also passed through generic effect callbacks */
    union { void *address; u16 *flags; } image; /* +0x04: image address and its leading flag halfword */
    u8 unk8;
    u8 id;
    s16 state;
    union { s16 s; u16 u; } unkC;
    s16 direction;
    union { s16 s; u16 u; u8 low_byte; } timer;
    s16 duration;
    u16 field_14;
    s16 x;
    s16 y;
    union { s16 s; u16 u; } z;
    u8 status;
    u8 pad1D[3];
    u8 pad_20[0x2];
    u8 pad22[0x2E];
    u8 pad_50[0x2];
    union { s16 s; u16 u; } unk_52; /* +0x52 */
    u8 pad54[0x24];
    u8 pad_78[0x2];
    u8 pad7A[4];
    u8 pad_7E[0x2];
    u8 pad80[2];
    u8 pad_82[0x2];
    u8 pad84[0x14];
} B22_81893474_EffectState;

#endif
