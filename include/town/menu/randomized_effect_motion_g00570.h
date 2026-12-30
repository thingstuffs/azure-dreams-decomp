#ifndef TOWN_MENU_RANDOMIZED_EFFECT_MOTION_G00570_H
#define TOWN_MENU_RANDOMIZED_EFFECT_MOTION_G00570_H

#include "common.h"
#include "engine/node/registration.h"
#include "shared/sprite_source.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "sdk/libgte.h"

/* Body installed by create_scattered_motion_object and called through invoke_motion_burst_callback. */
typedef struct RandomizedEffectMotionBody {
    /* 0x00 */ void (*callback)(struct RandomizedEffectMotionBody *, ObjectPosition *, SpriteFrameState *);
    /* 0x04 */ u8 pad_04[0x1E];
    /* 0x22 */ s16 variant;
    /* 0x24 */ s32 ticks_left;
    /* 0x28 */ u8 pad_28[4];
    /* 0x2C */ s32 deceleration_x;
    /* 0x30 */ s32 deceleration_y;
    /* 0x34 */ s32 deceleration_z;
} RandomizedEffectMotionBody;

#include "engine/graphics/sprite_animation.h"
extern s16 randomized_effect_base_angles[];
extern u8 *randomized_effect_sprite_sources[];

extern void decrease_primitive_brightness_and_mark_cleanup(RandomizedEffectMotionBody *state,
                                                           ObjectPosition *unused_position, SpriteFrameState *sprite);

extern SpriteSourceEntry *randomized_effect_animation_lists[];

void init_scattered_effect_sprite(RandomizedEffectMotionBody *obj, ObjectPosition *position, SpriteFrameState *sprite);
void update_motion_and_reset_appearance(RandomizedEffectMotionBody *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite);

#endif
