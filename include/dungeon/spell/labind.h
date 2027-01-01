#ifndef DUNGEON_SPELL_LABIND_H
#define DUNGEON_SPELL_LABIND_H

#include "common.h"

typedef struct GrowingTargetBurstBody {
    /* PAD: Bytes 0x04-0x47, 0x4E-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    struct TimedSpellBody *parent_effect;
    u8 pad4[0x44];
    u16 timer;
    s16 scale_reset_state;
    u16 state;
} GrowingTargetBurstBody;

#endif
