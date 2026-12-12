#ifndef DUNGEON_MONSTER_BLOCK_EXPAND_SHRINK_EFFECT_H
#define DUNGEON_MONSTER_BLOCK_EXPAND_SHRINK_EFFECT_H

#include "common.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"

/* Body of the grow-then-shrink effect node: phase 0 grows and brightens, 1 sets the fade state, 2 shrinks and
 * fades; the node is removed when the timer reaches zero. The creator stores the owner actor and a sprite command. */
typedef struct ExpandShrinkEffectBody {
    u8 pad_00[0x1C];
    s16 phase;
    u8 pad_1E[0x6];
    s16 timer;
    s16 duration;
    u8 pad_28[0x18];
    ActorRecord *actor;
    u8 pad_44[0x36];
    SpritePartTexture sprite_source;
} ExpandShrinkEffectBody;

#endif
