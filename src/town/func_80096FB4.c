/* Recovered retail twin. */
#include "common.h"
#include "shared/town_handler_entries.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h"
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "slus.h"
#include "town.h"
#include "town/player/position_handlers.h"

#include "town/player.h"

void init_sound_threshold_action(TownPlayerRecord *record, ObjectPosition *unused_position, s32 setup_value) {
    SD_Call(0x512);
    store_input_angle(record);
    dispatch_selected_entry_if_nonzero(action_object_handler_table, record, (void *)(setup_value));
    record->action_callback = update_airborne_object_until_ground;
}
