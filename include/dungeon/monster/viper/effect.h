#ifndef INCLUDE_DUNGEON_MONSTER_VIPER_EFFECT_H
#define INCLUDE_DUNGEON_MONSTER_VIPER_EFFECT_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"

/* ViperTimedEffectBody.state: the stolen item goes down the throat. */
enum ViperSwallowState {
    VIPER_SWALLOW_BEGIN = 0,
    VIPER_SWALLOW_SHRINK = 1,
    VIPER_SWALLOW_SINK = 2,
    VIPER_SWALLOW_END = 3, /* An offscreen start skips straight to END. The next update marks the sprite for removal. */
};

/* Timed visual state shared by the item-grab effect creator and its callback. */
typedef struct ViperTimedEffectBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0x9A keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    s16 timer;
    u8 pad_98[0x3];
    u8 state;
} ViperTimedEffectBody;

#endif
