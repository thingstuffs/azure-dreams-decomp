/* position upper bound. */
#include "town/player/position/jump_ceiling_probes_and_clamp.h"
#include "town/player.h"

/*
 * Returns the greatest result of the four upper bound probe points for the position, with
 * position_upper_bound_z_offset taken off its Z.
 */
s32 query_position_upper_bound(ObjectPosition *position) {
    LocalVec pos;

    pos.x = position->x.v;
    pos.y = position->y.v;
    pos.z = position->z.v - position_upper_bound_z_offset;
    return find_greatest_surface_z_over_probes(&pos, town_upper_bound_probe_samples_pointer, 4);
}

/* Set the player's Z to z, stop vertical motion, copy Z to the collision motion and raise player_z_sync_flag. */
void set_player_z_and_sync_collision(ObjectPosition *motion, s32 z) {
    player_z_sync_flag = 1;
    motion->z.v = z;
    motion->velocity_z.v = 0;
    copy_z_to_collision_motion(motion);
}

/* For a negative Z offset, clamp Z to the fixed-point ceiling value minus one and stop vertical motion at the limit. */
void update_position_upper_bound(ObjectPosition *position) {
    s32 upper_bound;

    if (position_upper_bound_z_offset < 0) {
        upper_bound = (query_position_upper_bound((position)) << 0x10) - 1;
        if (upper_bound >= position->z.v) {
            set_player_z_and_sync_collision(position, upper_bound);
        }
    }
}
