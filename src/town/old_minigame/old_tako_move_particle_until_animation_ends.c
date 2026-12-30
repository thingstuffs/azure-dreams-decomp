#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/effect.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Moves and animates a particle and marks it for removal when its animation ends. */
void old_tako_move_particle_until_animation_ends(void *body, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    old_minigame_advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        u16 *flags = &NODE_HEADER(body)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
