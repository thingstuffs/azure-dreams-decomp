#include "town/person/jump_motion.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/player.h"
#include "town/person/airborne_heading_tables.h"


#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object.h"
#include "town/data.h"

/* Advances a jump through ascent and descent, clamping the landing height. */
void update_jump_motion(TownObjectRecord *actor, ObjectPosition *motion, struct SpriteFrameState *sprite, s16 jump_velocity)
{
    s16 state;

    state = ((s16)actor->sequence_step);
    switch (state) {
    case 0:
        initialize_object_entries(actor, sprite, &person_jump_ascent_entries);
        motion->velocity_z.w.i = jump_velocity;
        actor->sequence_step++;
        break;

    case 1:
        motion->z.v += motion->velocity_z.v;
        add_vertical_gravity(motion);
        if (motion->velocity_z.v >= 0) {
            initialize_object_entries(actor, sprite, &person_jump_descent_entries);
            actor->sequence_step++;
        }
        break;

    case 2:
        motion->z.v += motion->velocity_z.v;
        if (query_lowered_transform_position(motion) < motion->z.w.i) {
            motion->velocity_z.v = 0;
            motion->z.w.i = query_lowered_transform_position(motion);
            actor->sequence_step = 0;
            actor->phase++;
        } else {
            add_vertical_gravity(motion);
        }
        break;
    }
}
