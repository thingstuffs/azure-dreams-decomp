#ifndef DUNGEON_OVL_7E711800_H
#define DUNGEON_OVL_7E711800_H
#include "common.h"
#include "m2c_compat.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite.h"
#include "sdk/rand.h"
/* Subtracts 12 from the object counter and sets flags when it reaches zero. */
#ifndef NULL
#define NULL 0
#endif

/* Creates an object with randomized position offsets and initializes its state and callbacks. */
ObjectNodeHeader *allocate_list_node(s32, void *);
extern s16 pulsing_bolt_effect_updated;
void decrement_effect_counter_by_twelve(JitteredCountdownParticleBody *object);
void create_jittered_countdown_effect(
    ObjectNodeHeader *source, s16 field_14_value, u32 color, s16 field_32_value,
    s16 x_offset, s16 y_offset, s16 z_offset);
#endif
