/* The first cue starts the delay before the sprite flies in. A second cue sends it off screen. */
#include "shared/sprite_frame_state.h"
#include "engine/effect/sine_motion_effect.h"
#include "shared/object_flags.h"

#include "common.h"
#include "shared/object_node.h"

#include "engine/effect.h"
#include "slus.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "engine/effect/cd_cue_effect_triggers.h"

/* SineMotionBody.state. */
enum SineMotionPhase {
    SINE_MOTION_WAIT_TRIGGER = 0,
    SINE_MOTION_DELAY = 1, /* 96 ticks */
    SINE_MOTION_FLY_IN = 2, /* a quarter of a sine wave */
    SINE_MOTION_TURN = 3,
    SINE_MOTION_REST = 4, /* for SineMotionBody.wait ticks */
    SINE_MOTION_SWING_OUT = 5, /* swing to the other end */
    SINE_MOTION_SWING_BACK = 6, /* then REST again */
    SINE_MOTION_LEAVE = 7,
};

/* Triggers the node's sine motion effect, if it runs one: a waiting one starts, a shown one leaves. */
void trigger_sine_motion_effect(ObjectNodeHeader *node) {
    if (node->update_callback == update_sine_motion_effect) {
        SineMotionBody *effect = NODE_BODY(node);

        effect->trigger = CUE_SIGNAL_SET;
    }
}

static __inline__ void advance_sine_phase(SineMotionBody *effect) {
    effect->timer = 0;
    effect->state++;
}

/* Always test the cue after the normal transition for this tick. */
static __inline__ void check_exit_cue(SineMotionBody *effect) {
    if (effect->trigger != CUE_SIGNAL_CLEAR) {
        effect->trigger = CUE_SIGNAL_CLEAR;
        effect->timer = 0;
        effect->state = SINE_MOTION_LEAVE;
    }
}

/* Accelerate by half the error, rounding towards zero on either side of centre. */
static __inline__ void swing_axis(Fixed1616 *position, Fixed1616 *velocity,
                                  s32 center_offset, s32 target_offset) {
    s32 displacement = position->v + center_offset;
    s32 acceleration = (target_offset - displacement) / 2;
    s32 speed = velocity->v + acceleration;

    velocity->v = speed;
    position->v += speed;
}

/* Flag the departing sprite for the next object list cleanup. */
static __inline__ void request_sine_removal(u16 *node_flags) {
    *node_flags |= NODE_REMOVE;
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}

/* Advances a triggered sprite through curved and oscillating motion, then detaches it from its parent. */
void update_sine_motion_effect(
    SineMotionBody *effect,
    ObjectPosition *position,
    SpriteFrameState *sprite) {
    effect->timer++;
    advance_sprite_animation_and_textures(sprite);

    switch (effect->state) {
    case SINE_MOTION_WAIT_TRIGGER:
        if (effect->trigger != CUE_SIGNAL_CLEAR) {
            effect->trigger = CUE_SIGNAL_CLEAR;
            advance_sine_phase(effect);
        }
        return;
    case SINE_MOTION_DELAY:
        if (effect->timer >= 96) {
            advance_sine_phase(effect);
        }
        return;
    case SINE_MOTION_FLY_IN:
        position->x.v = WORLD_UNITS(416) - ((rsin(effect->timer << 4) >> 4) << 16);
        position->y.v = ((rcos(effect->timer << 4) >> 4) << 14) + WORLD_UNITS(32);
        if (effect->timer >= 64) {
            advance_sine_phase(effect);
        }
        return;
    case SINE_MOTION_TURN:
        position->x.v = WORLD_UNITS(192) - ((rcos(effect->timer << 5) >> 4) << 13);
        position->y.v = ((rsin(effect->timer << 5) >> 4) << 12) + WORLD_UNITS(32);
        if (effect->timer >= 32) {
            position->z.v = WORLD_UNITS(128);
            effect->wait = (rand() % 64) + 32;
            advance_sine_phase(effect);
        }
        return;
    case SINE_MOTION_REST:
        if (effect->timer >= effect->wait) {
            advance_sine_phase(effect);
        }
        check_exit_cue(effect);
        return;
    case SINE_MOTION_SWING_OUT:
        swing_axis(&position->x, &position->velocity_x, -WORLD_UNITS(216),
                   ((rcos((effect->timer + 256) << 3) >> 4) * 3) << 11);
        swing_axis(&position->y, &position->velocity_y, -WORLD_UNITS(44),
                   (rcos(effect->timer << 3) >> 4) << 10);

        if (effect->timer >= 256) {
            advance_sine_phase(effect);
        }
        check_exit_cue(effect);
        return;
    case SINE_MOTION_SWING_BACK:
        swing_axis(&position->x, &position->velocity_x, -WORLD_UNITS(216),
                   ((rcos(effect->timer << 4) >> 4) * 3) << 11);
        swing_axis(&position->y, &position->velocity_y, -WORLD_UNITS(44),
                   (rcos((effect->timer + 128) << 4) >> 4) << 10);

        if (effect->timer >= 128) {
            effect->wait = (rand() % 64) + 32;
            effect->timer = 0;
            effect->state = SINE_MOTION_REST;
        }

        check_exit_cue(effect);
        return;
    case SINE_MOTION_LEAVE:
        position->x.v += WORLD_UNITS(-12);
        position->y.v += WORLD_UNITS(2);
        if (effect->timer < 64) {
            return;
        }
        break;
    default:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
    }

    effect->parent->sine_motion_node = NULL;
    effect->parent->finished++;
    request_sine_removal(&NODE_HEADER(effect)->flags);
}
