#include "common.h"
#include "town/player.h"
#include "town/player/state.h"

#include "town/player/clear_global_slot_n_5_copy_source_slot_n_2_global_slot_n_2_api.h"

/*
 * Copies all three source coordinates into town collision state through the component helpers,
 * clearing their paired motion words.
 */
void sync_collision_motion_xyz(ObjectPosition *position) {
    copy_x_to_collision_motion(position);
    sync_collision_motion_y((position));
    copy_z_to_collision_motion((position));
}
