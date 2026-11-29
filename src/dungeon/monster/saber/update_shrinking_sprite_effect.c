#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"

#include "dungeon/monster/saber.h"
#include "shared/object_node.h"

/* Advance the actor, fade and shrink its sprite, and flag proximity or fade completion. */
void update_shrinking_sprite_effect(ReturningSpriteEffect *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite)
{
    s32 distance_x;
    s32 distance_y;
    u16 reduced_size;
    u16 sprite_size;

    position->x.v += effect->step[0];
    position->y.v += effect->step[1];
    position->z.v += effect->step[2];
    effect->step[0] += effect->step_delta[0];
    effect->step[1] += effect->step_delta[1];
    effect->step[2] += effect->step_delta[2];

    distance_x = __builtin_abs(effect->origin_x - position->x.w.i);
    if (distance_x < 0x10) {
        distance_y = __builtin_abs(effect->origin_y - position->y.w.i);
        if (distance_y < 0x10) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }

    sprite->color.c.r = effect->color.c.r * effect->fade / effect->fade_duration;
    sprite->color.c.g = effect->color.c.g * effect->fade / effect->fade_duration;
    sprite_size = sprite->scale_x;
    reduced_size = sprite_size - 0xC8;
    sprite_size = reduced_size;
    sprite->color.c.b = effect->color.c.b * effect->fade / effect->fade_duration;
    if ((s16)reduced_size < 0) {
        sprite_size = 0;
    }
    sprite->scale_x = sprite_size;
    sprite->scale_y = sprite_size;
    effect->fade = effect->fade - 8;
    advance_sprite_animation_and_textures(sprite);
    if (effect->fade <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
