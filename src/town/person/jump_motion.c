#include "common.h"
#include "town/data.h"
#include "town/person/airborne_heading_tables.h"
#include "town/person/jump_motion.h"
#include "town/person/motion.h"
#include "town/person/object.h"
#include "town/person/object/set_direction_animations.h"
#include "town/person/position.h"
#include "town/player.h"

/* A town person's jump.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Advances a jump through ascent and descent, clamping the landing height. */
void update_jump_motion(TownObjectRecord *actor, ObjectPosition *motion, struct SpriteFrameState *sprite,
                        s16 jump_velocity) {
    switch ((s16)actor->sequence_step) {
    case 0:
        set_direction_animations(actor, sprite, person_jump_ascent_entries);
        motion->velocity_z.w.i = jump_velocity;
        actor->sequence_step++;
        break;

    case 1:
        motion->z.v += motion->velocity_z.v;
        add_vertical_gravity(motion);
        if (motion->velocity_z.v >= 0) {
            set_direction_animations(actor, sprite, person_jump_descent_entries);
            actor->sequence_step++;
        }
        break;

    case 2:
        motion->z.v += motion->velocity_z.v;
        if (query_ground_height(motion) < motion->z.w.i) {
            motion->velocity_z.v = 0;
            motion->z.w.i = query_ground_height(motion);
            actor->sequence_step = 0;
            actor->phase++;
        } else {
            add_vertical_gravity(motion);
        }
        break;
    }
}

/* Update jump motion with an initial vertical velocity of -10. */
void update_person_jump_at_speed_10(TownObjectRecord *jump_state, ObjectPosition *position,
                                    struct SpriteFrameState *sprite) {
    update_jump_motion(jump_state, position, sprite, -0xA);
}
