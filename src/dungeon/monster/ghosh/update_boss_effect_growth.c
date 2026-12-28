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

/* Brighten and rotate the sprite, track its source position, then fade it out. */
void spin_and_fade_u_boat_effect(GhoshTrackedFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    ObjectPosition *source;
    SpriteFrameState *owner;
    s16 duration;
    s16 mode;
    s32 grow_scale;
    s32 shrink_scale;
    u16 angle;
    u16 current_mode;
    u16 next_angle;
    u16 grow_step;
    u16 shrink_step;
    u16 owner_value;
    ObjectNodeHeader *parent;

    parent = NODE_HEADER(effect->owner);
    source = effect->source_position;
    owner = parent->sprite;
    angle = sprite->angle_z;
    owner_value = owner->depth_bias;
    next_angle = angle + 0x190;
    sprite->angle_z = next_angle;
    sprite->depth_bias = owner_value;
    if (next_angle > ANGLE_FULL_TURN) {
        sprite->angle_z = next_angle - ANGLE_FULL_TURN;
    }

    mode = effect->phase;
    current_mode = effect->phase;
    switch (mode) {
    case 0:
        grow_step = effect->phase_ticks + 1;
        duration = effect->phase_duration;
        grow_scale = ((grow_step << 16) >> 9) / duration;
        effect->phase_ticks = grow_step;
        sprite->color.c.r = grow_scale;
        sprite->color.c.g = grow_scale;
        sprite->color.c.b = grow_scale;
        if (effect->phase_ticks >= 5) {
            effect->phase++;
            return;
        }
        return;
    case 1:
    {
        if (ghosh_scripted_actor == 0) {
            effect->phase = current_mode + 1;
            effect->phase_duration = 0x14;
            effect->phase_ticks = 0x14;
        }
        if (owner->frameTable == ghosh_uboat_surface_direction_frames) {
            effect->phase_duration = 0x14;
            effect->phase_ticks = 0x14;
            effect->phase++;
        }
        position->x.v = source->x.v;
        position->y.v = source->y.v;
        position->z.v = source->z.v;
        return;
    }
    case 2:
        shrink_step = effect->phase_ticks - 1;
        shrink_scale = ((shrink_step << 16) >> 9) / effect->phase_duration;
        effect->phase_ticks = shrink_step;
        sprite->color.c.r = shrink_scale;
        sprite->color.c.g = shrink_scale;
        sprite->color.c.b = shrink_scale;
        if (effect->phase_ticks <= 0) {
            NODE_MARK_REMOVE(effect);
        }

        return;
    default:
        return;
    }
}
