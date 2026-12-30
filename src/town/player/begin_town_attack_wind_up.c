#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/position_handlers.h"

/* Selects attack_wind_up_direction_frames and installs update_timed_ground_action with action count 6. */
void begin_town_attack_wind_up(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                               struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(attack_wind_up_direction_frames, player, sprite);
    player->action_callback = update_timed_ground_action;
    player->timer = 6;
}
