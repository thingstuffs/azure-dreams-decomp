#include "common.h"
#include "town/player/action_reset_data.h"
#include "town/player/object_initialization_g00546.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player.h"



/* Initialize the record from global data, clear the global flag, and set its table and counter. */
void initialize_record_with_default_handler(TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(expiring_movement_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &tick_countdown_and_initialize_target;
    player->timer = 8;
}
