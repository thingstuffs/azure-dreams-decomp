#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Move and tint the particle only while its Z speed is nonzero. Mark it for removal when the animation
 * loops or ends. */
void old_tako_update_tinted_animated_particle(void *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 velocity;
    u8 brightness;
    __typeof__(position->z.v) previous_z;

    velocity = position->velocity_z.v;
    if (velocity != 0) {
        previous_z = position->z.v;
        position->z.v = previous_z + velocity;
        position->velocity_z.v += WORLD_UNITS(3) / 2;
        brightness = sprite->color.c.b - 0x20;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    }
    old_minigame_advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {

        NODE_SET_REMOVE(object);
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
