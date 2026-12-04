#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/ifrit.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"


/* Advances object motion, decrements its timer, and flags expiration. */
void tick_object_motion_and_expire(ActorImpactEffectBody *object_data, ObjectPosition *motion, SpriteFrameState *work_data)
{
    ActorImpactEffectBody *object = object_data;
    SpriteFrameState *work= work_data;
    s16 timer;

    work->color.word -= object->color_step;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    timer = object->lifetime - 1;
    object->lifetime = timer;
    if (timer <= 0) {
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

    advance_sprite_animation_and_textures(work);
}
