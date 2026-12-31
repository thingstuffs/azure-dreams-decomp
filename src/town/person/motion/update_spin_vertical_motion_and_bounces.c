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
void update_spin_vertical_motion_and_bounces(TownObjectRecord *entity, ObjectPosition *position,
                                             SpriteFrameState *sprite) {
    entity->heading += ANGLE_QUARTER_TURN;
    position->z.v += position->velocity_z.v;
    if (query_ground_height(position) < position->z.w.i) {
        position->z.w.i = query_ground_height(position);
        entity->work_90--;
        if (entity->work_90 <= 0) {
            position->velocity_z.v = 0;
            entity->heading = entity->origin_heading;
            start_random_wait_before_reaction_jump(entity, position, sprite);
            return;
        }
        if (select_object_setup_path(entity, position, sprite) == 0) {
            start_person_spinning_jump(entity, position, sprite);
            return;
        }
    } else {
        add_vertical_gravity(position);
    }
}
