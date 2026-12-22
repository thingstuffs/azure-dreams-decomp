/* position upper bound. */
#include "town/player/position_upper_bound_g00540.h"
#include "town/player.h"

/*
 * Subtracts D_800FE5D4 from a copy of Z and returns max_position_minus_z over four entries from
 * town_upper_bound_probe_samples_pointer.
 */
s32 query_position_upper_bound(ObjectPosition *position) {
    LocalVec pos;

    pos.x = (u32)position->x.v;
    pos.y = position->y.v;
    pos.z = position->z.v - position_upper_bound_z_offset;
    return max_position_minus_z(&pos, town_upper_bound_probe_samples_pointer, 4);
}

/* Set the record value, clear its secondary value, and refresh it with the global flag set. */
void set_player_z_and_sync_collision(ObjectPosition *motion, s32 value) {
    player_z_sync_flag = 1;
    motion->z.v = value;
    motion->velocity_z.v = 0;
    copy_z_to_collision_motion(motion);
}

/* Update the record to the computed upper bound when the global state permits. */
void update_position_upper_bound(ObjectPosition *position) {
    s32 upper_bound;

    if (position_upper_bound_z_offset < 0) {
        upper_bound = (query_position_upper_bound((position)) << 0x10) - 1;
        if (upper_bound >= position->z.v) {
            set_player_z_and_sync_collision(position, upper_bound);
        }
    }
}
