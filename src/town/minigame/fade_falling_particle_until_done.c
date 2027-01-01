#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "town/minigame.h"

/* Move the particle, apply gravity and change its shade only when Z velocity is nonzero.
 * Mark it for removal when the animation loops or ends. */
void fade_falling_particle_until_done(void *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 velocity;
    u8 shade;

    velocity = position->velocity_z.v;
    if (velocity != 0) {
        position->z.v += velocity;
        position->velocity_z.v += WORLD_UNITS(3) / 2;

        shade = sprite->color.c.b - 0x20;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
    }

    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(effect);
    }
}
