#ifndef SHARED_TOWN_HANDLER_ENTRIES_H
#define SHARED_TOWN_HANDLER_ENTRIES_H
#include "shared/action_handler_tables_data.h"

/* Sprite mode selects a row of eight direction frames. Null rows are skipped. Only the reset table has a declared
 * length of two. */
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
