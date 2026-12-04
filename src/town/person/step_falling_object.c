#include "common.h"
#include "shared/entity.h"
#include "records/Rec_D_80082D58.h"
#include "town/person/position.h"
#include "engine/node.h"
#include "town/player.h"
#include "town/scene.h"

#include "town/person.h"
#include "town/data.h"
#include "town/person/falling_effect_data.h"


/* Advance motion and handle ground contact or continued movement. */
void step_falling_object(OwnerCallbackObject *entity, ObjectPosition *motion, SpriteFrameState *output)
{
    s32 *velocity;
    u16 contacts_left;

    velocity = falling_object_xy_velocity;
    motion->x.v += velocity[0];
    motion->y.v += velocity[1];
    motion->z.v += motion->velocity_z.v;
    if (query_lowered_transform_position(motion) < motion->z.w.i) {
        motion->z.w.i = query_lowered_transform_position(motion);
        contacts_left = entity->contacts_left - 1;
        entity->contacts_left = contacts_left;
        if ((s16)contacts_left < 0) {
            unlink_node_if_registered(entity);
            initialize_falling_object_sprite(entity, motion, output);
            return;
        }
        set_bounce_velocity(entity, motion, output);
        return;
    }
    add_vertical_gravity(motion);
}
