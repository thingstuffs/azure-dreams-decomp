#include "dungeon/actor/actor_page.h"
#include "common.h"
#include "dungeon/monster/ghosh/tracked_fade.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh_frames.h"
#include "shared/direction.h"

enum {
    GHOSH_TRACK_BRIGHTEN = 0,
    GHOSH_TRACK_FOLLOW = 1,
    GHOSH_TRACK_FADE = 2
};

/* Brighten and rotate the sprite, track its source position, then fade it out. */
void spin_and_fade_u_boat_effect(GhoshTrackedFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    ObjectPosition *source;
    SpriteFrameState *owner_sprite;
    s16 duration;
    s16 mode;
    s32 fade_in_level;
    s32 fade_out_level;
    u16 angle;
    u16 current_mode;
    u16 next_angle;
    u16 fade_in_tick;
    u16 fade_out_tick;
    u16 depth_bias;
    ObjectNodeHeader *parent;

    parent = NODE_HEADER(effect->owner);
    source = effect->source_position;
    owner_sprite = parent->sprite;
    angle = sprite->angle_z;
    depth_bias = owner_sprite->depth_bias;
    next_angle = angle + 0x190;
    sprite->angle_z = next_angle;
    sprite->depth_bias = depth_bias;
    if (next_angle > ANGLE_FULL_TURN) {
        sprite->angle_z = next_angle - ANGLE_FULL_TURN;
    }

    mode = effect->phase;
    current_mode = effect->phase;
    switch (mode) {
    case GHOSH_TRACK_BRIGHTEN:
        fade_in_tick = effect->phase_ticks + 1;
        duration = effect->phase_duration;
        fade_in_level = ((fade_in_tick << 16) >> 9) / duration;
        effect->phase_ticks = fade_in_tick;
        sprite->color.c.r = fade_in_level;
        sprite->color.c.g = fade_in_level;
        sprite->color.c.b = fade_in_level;
        if (effect->phase_ticks >= 5) {
            effect->phase++;
            return;
        }
        return;
    case GHOSH_TRACK_FOLLOW:
    {
        if (ghosh_scripted_actor == 0) {
            effect->phase = current_mode + 1;
            effect->phase_duration = 0x14;
            effect->phase_ticks = 0x14;
        }
        if (owner_sprite->frameTable == ghosh_uboat_surface_direction_frames) {
            effect->phase_duration = 0x14;
            effect->phase_ticks = 0x14;
            effect->phase++;
        }
        position->x.v = source->x.v;
        position->y.v = source->y.v;
        position->z.v = source->z.v;
        return;
    }
    case GHOSH_TRACK_FADE:
        fade_out_tick = effect->phase_ticks - 1;
        fade_out_level = ((fade_out_tick << 16) >> 9) / effect->phase_duration;
        effect->phase_ticks = fade_out_tick;
        sprite->color.c.r = fade_out_level;
        sprite->color.c.g = fade_out_level;
        sprite->color.c.b = fade_out_level;
        if (effect->phase_ticks <= 0) {
            NODE_MARK_REMOVE(effect);
        }

        return;
    default:
        return;
    }
}
