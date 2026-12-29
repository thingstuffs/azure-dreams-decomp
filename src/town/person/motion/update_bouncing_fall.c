#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/person/state.h"
#include "town/player.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Apply gravity in flight. On landing, decrement the count and stop at zero. Otherwise jump again unless script or
 * map-change handling takes over. */
void update_bouncing_fall(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->z.v += motion->velocity_z.v;
    if (query_ground_height(motion) < motion->z.w.i) {
        motion->z.w.i = query_ground_height(motion);
        entity->work_90--;
        if (entity->work_90 <= 0) {
            motion->velocity_z.v = 0;
            func_800CDF94(entity, motion, sprite);
            return;
        }
        if (select_object_setup_path(entity, motion, sprite) == 0) {
            start_actor_reaction_jump(entity, motion, sprite);
            return;
        }
    } else {
        add_vertical_gravity(motion);
    }
}
