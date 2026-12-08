/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
#include "town/player/action_reset_data.h"
#include "town/player/object_initialization_g00546.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"


/*
 * Selects target_countdown_direction_frames, clears town_action_reset_byte, and installs tick_countdown_and_initialize_target
 * with count 0x15.
 */
#include "town/player/action_initializers.h"
#include "town/player.h"

void init_twenty_one_tick_target_action(TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_countdown_direction_frames, record, sprite);
    town_action_reset_byte[0] = 0;
    record->sub_callback = &tick_countdown_and_initialize_target;
    record->timer = 0x15;
}
