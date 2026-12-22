#include "common.h"
#include "shared/entity.h"
#include "town/person.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/player.h"



/* Advance motion and handle reaching the position limit. */
void advance_reaction_motion_to_limit(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    if (query_lowered_transform_position(motion) < motion->z.w.i) {
        motion->z.w.i = query_lowered_transform_position(motion);
        object->unk_90--;
        if ((s16)object->unk_90 <= 0) {
            motion->velocity_z.v = 0;
            choose_reaction_action_and_heading(object, motion, sprite);
            return;
        }
        start_reaction_countdown(object, motion, sprite);
        return;
    }
    add_vertical_gravity(motion);
}
