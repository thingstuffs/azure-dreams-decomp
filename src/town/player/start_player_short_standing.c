#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/object.h"

/* Selects reset_countdown_direction_frames and installs update_standing_player_and_item_menu with action count 21. */
void start_player_short_standing(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(reset_countdown_direction_frames, player, sprite);
    player->action_callback = &update_standing_player_and_item_menu;
    player->timer = 21;
}
