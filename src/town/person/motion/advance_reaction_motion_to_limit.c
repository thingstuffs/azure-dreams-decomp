#include "common.h"
#include "shared/entity.h"
#include "town/person.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/player.h"



/* Let the person fall; on the ground start the next reaction countdown, or, after the last one, choose a new
 * reaction. */
void advance_reaction_motion_to_limit(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->z.v += motion->velocity_z.v;
    if (query_ground_height(motion) < motion->z.w.i) {
        motion->z.w.i = query_ground_height(motion);
        object->work_90--;
        if (object->work_90 <= 0) {
            motion->velocity_z.v = 0;
            choose_reaction_action_and_heading(object, motion, sprite);
            return;
        }
        start_reaction_countdown(object, motion, sprite);
        return;
    }
    add_vertical_gravity(motion);
}
