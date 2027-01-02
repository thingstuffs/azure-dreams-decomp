#include "shared/object_node.h"
#include "common.h"
#include "shared/sprite_source.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/motion/variant_effect_with_random_motion.h"
#include "slus.h"

/* Moves, slows, drops and spins an effect piece, dims it if fade_color is set and removes it when its lifetime ends. */
void update_directed_or_scattered_particle(VariantEffectWithRandomMotionBody *effect, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    s32 velocity_x;
    u8 brightness;

    if (sprite->frame_entry != NULL) {
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_ENDED) {
            select_sprite_source_entry(sprite, effect->sprite_entries, 0);
        }
    }
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    velocity_x = position->velocity_x.v;
    position->z.v += position->velocity_z.v;
    position->velocity_x.v = (velocity_x - (velocity_x >> 4));
    position->velocity_y.v -= position->velocity_y.v >> 4;
    position->velocity_z.v += WORLD_UNITS(4);
    if (effect->fade_color != 0) {
        brightness = sprite->color.c.r;
        if (brightness != 0) {
            brightness -= 8;
            sprite->color.c.r = brightness;
            sprite->color.c.b = brightness;
            sprite->color.c.g = brightness;
        }
    }
    sprite->angle_x += effect->angle_x_step;
    sprite->angle_y += effect->angle_y_step;
    effect->lifetime--;
    if (effect->lifetime <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
