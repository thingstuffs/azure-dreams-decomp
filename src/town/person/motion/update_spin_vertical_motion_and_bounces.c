#include "town/person/state.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/player.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "shared/direction.h"

/* Spin the person a quarter turn per call while it bounces; after the last bounce, stop it and restore its original
 * heading. */
void update_spin_vertical_motion_and_bounces(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite) {
    entity->heading += ANGLE_QUARTER_TURN;
    motion->z.v += motion->velocity_z.v;
    if (query_ground_height(motion) < motion->z.w.i) {
        motion->z.w.i = query_ground_height(motion);
        entity->work_90--;
        if (entity->work_90 <= 0) {
            motion->velocity_z.v = 0;
            entity->heading = entity->origin_heading;
            func_800CDE9C(entity, motion, sprite);
            return;
        }
        if (select_object_setup_path(entity, motion, sprite) == 0) {
            func_800CDFF8(entity, motion, sprite);
            return;
        }
    } else {
        add_vertical_gravity(motion);
    }
}
