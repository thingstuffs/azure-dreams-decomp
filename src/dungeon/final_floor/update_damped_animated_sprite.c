#include "slus.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/sprite.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"

/* Moves an effect sprite that drifts upward while its sideways speed dies down, and removes it when its animation
 * ends. */
void update_damped_animated_sprite(void *entry, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 velocity_y;
    s32 velocity_x;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += WORLD_UNITS(-3) / 2;
    velocity_x = position->velocity_x.v;
    velocity_y = position->velocity_y.v;
    position->velocity_x.v = (velocity_x * 4) / 5;
    position->velocity_y.v = (velocity_y * 4) / 5;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(entry);
    }
}
