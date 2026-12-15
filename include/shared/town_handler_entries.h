#ifndef SHARED_TOWN_HANDLER_ENTRIES_H
#define SHARED_TOWN_HANDLER_ENTRIES_H
#include "shared/action_handler_tables_data.h"

/* dispatch_selected_entry_if_nonzero indexes 32-bit entries by the
 * record selector and tests for zero. The table extent is not established. */
extern u8 *approach_action_handler_table[];
extern u8 *randomized_action_direction_frames[];
extern u8 *type_three_action_handler_table[];
extern u8 *target_move_direction_frames[];
extern u8 *action_state_direction_frames[];
extern u8 *ground_action_direction_frames[];
extern u8 *countdown_expiry_direction_frames[];
extern u8 *movement_action_direction_frames[];
extern u8 *input_action_direction_frames[];
extern u8 *counted_action_handler_table[];
extern u8 *position_interaction_direction_frames[];
extern u8 *input_object_direction_frames[];
extern u8 *target_countdown_direction_frames[];
extern u8 *reset_countdown_direction_frames[];
extern u8 *D_800D01A0[];
extern u8 *target_action_direction_frames[];

extern u8 *D_800D00C0[];
extern u8 *periodic_action_direction_frames[];
extern u8 *player_reset_direction_frames[2];

#endif
