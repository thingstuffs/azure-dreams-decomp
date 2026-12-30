#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Moves a falling particle along Z under gravity while darkening it, and marks it for removal when its animation
 * ends. */
void old_tako_update_tinted_particle(void *object, ObjectPosition *motion, SpriteFrameState *visual) {
    s32 velocity;
    u8 brightness;
    __typeof__(motion->z.v) previous_z;

    velocity = motion->velocity_z.v;
    if (velocity != 0) {
        previous_z = motion->z.v;
        motion->z.v = previous_z + velocity;
        motion->velocity_z.v += WORLD_UNITS(3) / 2;
        brightness = visual->color.c.b - 0x20;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = brightness;
    }
    old_minigame_advance_sprite_animation_and_textures(visual);
    if (visual->flags & SPRITE_ANIM_DONE) {
        u16 *flags = &NODE_HEADER(object)->flags;

        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
