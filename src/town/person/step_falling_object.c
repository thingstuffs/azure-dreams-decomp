#include "common.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "engine/node.h"
#include "town/player.h"
#include "town/scene.h"

#include "town/person.h"
#include "town/data.h"
#include "town/person/falling_effect_data.h"


/* Advance motion and handle ground contact or continued movement. */
void step_falling_object(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 *velocity;

    velocity = falling_object_xy_velocity;
    motion->x.v += velocity[0];
    motion->y.v += velocity[1];
    motion->z.v += motion->velocity_z.v;
    if (query_lowered_transform_position(motion) < motion->z.w.i) {
        motion->z.w.i = query_lowered_transform_position(motion);
        object->unk_90--;
        if ((s16)object->unk_90 < 0) {
            unlink_node_if_registered(object);
            initialize_falling_object_sprite(object, motion, sprite);
            return;
        }
        set_bounce_velocity(object, motion, sprite);
        return;
    }
    add_vertical_gravity(motion);
}
