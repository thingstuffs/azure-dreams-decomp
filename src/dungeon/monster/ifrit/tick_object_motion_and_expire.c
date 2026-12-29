#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/ifrit.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"


/* Updates an Ifrit effect particle: moves it, applies its color step, animates it and marks it for removal when its
 * lifetime ends. */
void tick_object_motion_and_expire(ActorImpactEffectBody *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    sprite->color.word -= body->color_step;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    body->lifetime--;
    if (body->lifetime <= 0) {
        NODE_MARK_REMOVE(body);
    }

    advance_sprite_animation_and_textures(sprite);
}
