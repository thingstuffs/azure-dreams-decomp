#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/person/state.h"
#include "town/player.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Advance motion, clamp at its limit, and handle the remaining steps. */
void advance_motion_and_clamp_limit(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    if (query_lowered_transform_position(motion) < motion->z.w.i) {
        motion->z.w.i = query_lowered_transform_position(motion);
        entity->unk_90--;
        if ((s16)entity->unk_90 <= 0) {
            motion->velocity_z.v = 0;
            func_800CDF94(entity, motion, sprite);
            return;
        }
        if (select_object_setup_path(entity, motion, sprite) == 0) {
            initialize_actor_reaction_and_fixed_state(entity, motion, sprite);
            return;
        }
    } else {
        add_vertical_gravity(motion);
    }
}
