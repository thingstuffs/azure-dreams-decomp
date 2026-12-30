#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "slus.h"
#include "town/map/motion.h"

/* Update effect motion, fade its primitive, and flag expiration when its timer ends. */
void update_fading_effect_motion(FadingEffectMotionObject *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 shade;

    position->velocity_z.v += effect->velocity_z_acceleration;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    advance_sprite_animation_and_textures(sprite);
    shade = sprite->color.c.r;
    if (shade != 0) {
        shade -= 0x10;
        sprite->color.c.r = shade;
        sprite->color.c.b = shade;
        sprite->color.c.g = shade;
    }
    effect->timer--;
    if (effect->timer <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
