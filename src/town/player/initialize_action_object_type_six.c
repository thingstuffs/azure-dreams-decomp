#include "shared/town_handler_entries.h"
#include "common.h"
#include "town/player/record.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"


/* Selects the slot-six direction frames and installs handle_interactions_until_idle_timeout with count six. */
void begin_six_tick_player_landing(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(landing_direction_frames, player, sprite);
    player->action_callback = handle_interactions_until_idle_timeout;
    player->timer = 6;
}
