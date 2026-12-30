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
void update_bouncing_fall(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += position->velocity_z.v;
    if (query_ground_height(position) < position->z.w.i) {
        position->z.w.i = query_ground_height(position);
        entity->work_90--;
        if (entity->work_90 <= 0) {
            position->velocity_z.v = 0;
            start_random_wait_before_spinning_jump(entity, position, sprite);
            return;
        }
        if (select_object_setup_path(entity, position, sprite) == 0) {
            start_actor_reaction_jump(entity, position, sprite);
            return;
        }
    } else {
        add_vertical_gravity(position);
    }
}
