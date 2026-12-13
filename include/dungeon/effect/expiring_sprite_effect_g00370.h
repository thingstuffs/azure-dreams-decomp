#include "engine/node/allocation.h"
#ifndef DUNGEON_EFFECT_EXPIRING_SPRITE_EFFECT_G00370_H
#define DUNGEON_EFFECT_EXPIRING_SPRITE_EFFECT_G00370_H
/* Expiring sprite effect shared declarations. */

#include "common.h"
#include "dungeon/effect/radial_effect_segment.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "engine/node.h"

#include "shared/sprite_frame_state.h"

/* The creator saves the color at +0. The update fades it into the word drawn at +8. */
typedef struct DecayingPointBody {
    SpriteColor initial;
    SpriteColor faded;
    SpriteColor display;
    u8 pad_0C[0x26];
    s16 ticks_left;
    s16 lifetime;
} DecayingPointBody;

/* Functions defined in this translation unit. */
void create_offset_sprite_effect(ObjectNodeHeader *parent, s32 state_value, s16 x_offset, s16 y_offset, s32 z_offset, s32 motion_scale);
void update_expiring_sprite_effect(RadialEffectSegmentBody *effect, ObjectPosition *size_state);

#endif
