#include "shared/object_node.h"
#include "common.h"
#include "shared/sprite_source.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/effect/motion/variant_effect_with_random_motion.h"
#include "slus.h"

struct Dst;
struct Elem;


/* Advance effect motion, fade its primitive, and mark it for removal when its lifetime ends. */
void advance_effect_fade_and_remove(VariantEffectWithRandomMotionBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 velocity_x;
    u8 brightness;

    if (sprite->frame_entry != 0) {
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_ENDED) {
            select_record_entry_and_value(sprite, effect->sprite_entries, 0);
        }
    }
    motion->x.v = (s32) (motion->x.v + motion->velocity_x.v);
    motion->y.v = (s32) (motion->y.v + motion->velocity_y.v);
    velocity_x = motion->velocity_x.v;
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    motion->velocity_x.v = (velocity_x - (velocity_x >> 4));
    motion->velocity_y.v = (motion->velocity_y.v - (motion->velocity_y.v
        >> 4));
    motion->velocity_z.v += 0x40000;
    if (effect->fade_color != 0) {
        brightness = sprite->color.c.r;
        if (brightness != 0) {
            brightness -= 8;
            sprite->color.c.r = brightness;
            sprite->color.c.b = brightness;
            sprite->color.c.g = brightness;
        }
    }
    sprite->angle_x = (sprite->angle_x
        + effect->angle_x_step);
    sprite->angle_y = (sprite->angle_y
        + effect->angle_y_step);
    effect->lifetime--;
    if ((s16)effect->lifetime <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
