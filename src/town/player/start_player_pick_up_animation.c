#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/state.h"

void start_player_pick_up_animation(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(pick_up_direction_frames, player, sprite);
    player->action_callback = &slow_player_then_open_pending_item_menu;
    player->timer = 10;
}
