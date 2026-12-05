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
void step_falling_object(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *output)
{
    s32 *velocity;
    u16 contacts_left;

    velocity = falling_object_xy_velocity;
    motion->x.v += velocity[0];
    motion->y.v += velocity[1];
    motion->z.v += motion->velocity_z.v;
    if (query_lowered_transform_position(motion) < motion->z.w.i) {
        motion->z.w.i = query_lowered_transform_position(motion);
        contacts_left = object->unk_90 - 1;
        object->unk_90 = contacts_left;
        if ((s16)contacts_left < 0) {
            unlink_node_if_registered(object);
            initialize_falling_object_sprite(object, motion, output);
            return;
        }
        set_bounce_velocity(object, motion, output);
        return;
    }
    add_vertical_gravity(motion);
}
