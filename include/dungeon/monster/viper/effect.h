#ifndef INCLUDE_DUNGEON_MONSTER_VIPER_EFFECT_H
#define INCLUDE_DUNGEON_MONSTER_VIPER_EFFECT_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"

/* Timed visual state shared by the item-grab effect creator and its callback. */
typedef struct ViperTimedEffectBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0x9A keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x96];
    s16 timer;
    u8 pad_98[0x3];
    u8 state;
} ViperTimedEffectBody;

#endif
