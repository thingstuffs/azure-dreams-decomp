#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"

#include "dungeon/monster/saber.h"
#include "shared/object_node.h"

/* Move, shrink and fade the sprite. Mark it for removal when both horizontal distances from the origin are under 16
 * units or the fade counter runs out. */
void update_shrinking_sprite_effect(ReturningSpriteEffect *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    s32 distance_x;
    s32 distance_y;
    s16 reduced_size;
    u16 sprite_size;

    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;
    effect->velocity_x += effect->acceleration_x;
    effect->velocity_y += effect->acceleration_y;
    effect->velocity_z += effect->acceleration_z;

    distance_x = __builtin_abs(effect->origin_x - position->x.w.i);
    if (distance_x < 16) {
        distance_y = __builtin_abs(effect->origin_y - position->y.w.i);
        if (distance_y < 16) {
            NODE_MARK_REMOVE(effect);
        }
    }

    sprite->color.c.r = effect->color.c.r * effect->fade / effect->fade_duration;
    sprite->color.c.g = effect->color.c.g * effect->fade / effect->fade_duration;
    sprite_size = sprite->scale_x;
    reduced_size = sprite_size - 0xC8;
    sprite_size = reduced_size;
    sprite->color.c.b = effect->color.c.b * effect->fade / effect->fade_duration;
    if (reduced_size < 0) {
        sprite_size = 0;
    }
    sprite->scale_x = sprite_size;
    sprite->scale_y = sprite_size;
    effect->fade -= 8;
    advance_sprite_animation_and_textures(sprite);
    if (effect->fade <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
