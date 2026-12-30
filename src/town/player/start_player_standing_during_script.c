#include "common.h"
#include "town/minigame/tako_player_controls.h"
#include "shared/town_handler.h"
#include "town/player.h"

/* Select standing frames for the player and install dispatch_fallback_request. */
void start_player_standing_during_script(TownPlayerRecord *player, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(standing_direction_frames, player, sprite);
    player->action_callback = &dispatch_fallback_request;
}
