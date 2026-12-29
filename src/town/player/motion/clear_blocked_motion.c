#include "common.h"
#include "shared/position_views.h"
#include "town/player.h"
#include "town/player/motion.h"
#include "town/player/state.h"
#include "town/scene/collision.h"



/* Clear motion along blocked directions and update the affected axes. */
void clear_blocked_motion(ObjectPosition *motion)
{
    if (town_actor_control.collider.contact_counts[CONTACT_MIN_X] != 0 && motion->velocity_x.v < 0) {
        motion->velocity_x.v = 0;
        copy_x_to_collision_motion(motion);
    }

    if (town_actor_control.collider.contact_counts[CONTACT_MAX_X] != 0 && motion->velocity_x.v > 0) {
        motion->velocity_x.v = 0;
        copy_x_to_collision_motion(motion);
    }

    if (town_actor_control.collider.contact_counts[CONTACT_MIN_Y] != 0 && motion->velocity_y.v < 0) {
        motion->velocity_y.v = 0;
        sync_collision_motion_y(motion);
    }

    if (town_actor_control.collider.contact_counts[CONTACT_MAX_Y] != 0 && motion->velocity_y.v > 0) {
        motion->velocity_y.v = 0;
        sync_collision_motion_y(motion);
    }

    if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0 && motion->velocity_z.v > 0) {
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion(motion);
    }

    if (town_actor_control.collider.contact_counts[CONTACT_MIN_Z] != 0 && motion->velocity_z.v < 0) {
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion(motion);
    }
}
