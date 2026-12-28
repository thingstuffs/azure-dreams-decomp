#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/ifrit.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"


/* Updates an Ifrit effect particle: moves it, applies its color step, animates it and marks it for removal when its
 * lifetime ends. */
void tick_object_motion_and_expire(ActorImpactEffectBody *object_data, ObjectPosition *motion, SpriteFrameState *sprite)
{
    sprite->color.word -= object_data->color_step;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    object_data->lifetime--;
    if (object_data->lifetime <= 0) {
        NODE_MARK_REMOVE(object_data);
    }

    advance_sprite_animation_and_textures(sprite);
}
