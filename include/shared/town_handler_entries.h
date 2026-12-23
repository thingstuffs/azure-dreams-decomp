#ifndef SHARED_TOWN_HANDLER_ENTRIES_H
#define SHARED_TOWN_HANDLER_ENTRIES_H
#include "shared/action_handler_tables_data.h"

/* Each entry points to a row of eight direction frames. dispatch_selected_entry_if_nonzero selects
 * the entry by the sprite mode and tests it for zero. The table extents are not established. */
extern u8 *walk_direction_frames[];
extern u8 *run_direction_frames[];
extern u8 *expiring_movement_direction_frames[];
extern u8 *target_move_direction_frames[];
extern u8 *action_state_direction_frames[];
extern u8 *attack_wind_up_direction_frames[];
extern u8 *countdown_expiry_direction_frames[];
extern u8 *movement_action_direction_frames[];
extern u8 *input_action_direction_frames[];
extern u8 *pick_up_direction_frames[];
extern u8 *position_interaction_direction_frames[];
extern u8 *input_object_direction_frames[];
extern u8 *target_countdown_direction_frames[];
extern u8 *reset_countdown_direction_frames[];
extern u8 *target_action_direction_frames[];

extern u8 *landing_direction_frames[];
extern u8 *periodic_action_direction_frames[];
extern u8 *player_reset_direction_frames[2];

#endif
