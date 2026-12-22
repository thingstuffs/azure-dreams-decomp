#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "slus.h"
#include "town/map/motion.h"

/* Update effect motion, fade its primitive, and flag expiration when its timer ends. */
void update_fading_effect_motion(FadingEffectMotionObject *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    u8 shade;

    motion->velocity_z.v = motion->velocity_z.v + effect->velocity_z_acceleration;
    motion->x.v = motion->x.v + motion->velocity_x.v;
    motion->y.v = motion->y.v + motion->velocity_y.v;
    motion->z.v = motion->z.v + motion->velocity_z.v;
    advance_sprite_animation_and_textures(sprite);
    shade = sprite->color.c.r;
    if (shade != 0) {
        shade -= 0x10;
        sprite->color.c.r = shade;
        sprite->color.c.b = shade;
        sprite->color.c.g = shade;
    }
    effect->timer--;
    if ((s16)effect->timer <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
