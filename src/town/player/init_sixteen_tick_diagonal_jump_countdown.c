#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player/object.h"
#include "town.h"
#include "town/data.h"
#include "town/player/action_initializers.h"

/* Stops the town player, shows extended_record_action_direction_frames and launches the player after 16 ticks.
 */
void init_sixteen_tick_diagonal_jump_countdown(TownPlayerRecord *player, ObjectPosition *position,
                                               struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(extended_record_action_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &tick_countdown_and_initialize_object;
    player->timer = 16;
    clear_object_velocity((position));
}
