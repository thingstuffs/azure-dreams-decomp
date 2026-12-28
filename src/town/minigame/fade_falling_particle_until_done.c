#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "town/minigame.h"


/* Moves a falling particle along Z under gravity while darkening it, and marks it for removal when its animation
 * ends. */
void fade_falling_particle_until_done(void *effect, ObjectPosition *motion, SpriteFrameState *visual)
{
    s32 velocity;
    u8 shade;

    velocity = motion->velocity_z.v;
    if (velocity != 0) {
        motion->z.v += velocity;
        motion->velocity_z.v += WORLD_UNITS(3) / 2;

        shade = visual->color.c.b - 0x20;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = shade;
    }

    advance_sprite_animation_and_textures(visual);
    if (visual->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(effect);
    }
}
