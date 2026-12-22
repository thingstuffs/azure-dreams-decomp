#include "town/player/initialize_record_and_select_active_data.h"
#include "town/player/initialize_record_with_handler_table_api.h"
#include "common.h"
#include "town/player.h"
#include "town/player/motion.h"
#include "shared/sprite_frame_state.h"



/*
 * Copies motion parameters and initializes the handler table, then selects
 * initialize_scene_action_record as the deferred player action.
 */
void initialize_record_and_select_active_data(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    copy_motion_parameters_and_reset_flag(player, position);
    initialize_record_with_handler_table(player, position, sprite);
    town_player_action_callback = initialize_scene_action_record;
}
