#include "common.h"
#include "shared/position_views.h"
#include "town/player.h"
#include "town/player/motion.h"
#include "town/player/state.h"
#include "town/scene/collision.h"



/* Clear motion along blocked directions and update the affected axes. */
void clear_blocked_motion(ObjectPosition *motion)
{
    if (town_actor_control.collider.contact_counts[2] != 0 && motion->velocity_x.v < 0) {
        motion->velocity_x.v = 0;
        copy_x_to_collision_motion(motion);
    }

    if (town_actor_control.collider.contact_counts[3] != 0 && motion->velocity_x.v > 0) {
        motion->velocity_x.v = 0;
        copy_x_to_collision_motion(motion);
    }

    if (town_actor_control.collider.contact_counts[4] != 0 && motion->velocity_y.v < 0) {
        motion->velocity_y.v = 0;
        sync_collision_motion_y(motion);
    }

    if (town_actor_control.collider.contact_counts[5] != 0 && motion->velocity_y.v > 0) {
        motion->velocity_y.v = 0;
        sync_collision_motion_y(motion);
    }

    if (town_actor_control.collider.contact_counts[1] != 0 && motion->velocity_z.v > 0) {
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion(motion);
    }

    if (town_actor_control.collider.contact_counts[0] != 0 && motion->velocity_z.v < 0) {
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion(motion);
    }
}
