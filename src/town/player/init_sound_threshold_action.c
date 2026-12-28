#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"

#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "slus.h"
#include "town.h"
#include "town/player/position_handlers.h"

#include "town/player.h"

void begin_airborne_player_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    SD_Call(AUDIO_THROW);
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(action_object_direction_frames, player, sprite);
    player->action_callback = update_airborne_object_until_ground;
}
