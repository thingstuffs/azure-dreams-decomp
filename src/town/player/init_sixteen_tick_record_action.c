#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player/object.h"
#include "town.h"
#include "town/data.h"
#include "town/player/action_initializers.h"

/*
 * Selects extended_record_action_direction_frames, clears town_action_reset_byte and entity motion fields, and installs
 * tick_countdown_and_initialize_object with count 16.
 */
void init_sixteen_tick_diagonal_jump_countdown(TownPlayerRecord *player, ObjectPosition *motion_context, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(extended_record_action_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &tick_countdown_and_initialize_object;
    player->timer = 0x10;
    clear_object_velocity((motion_context));
}
