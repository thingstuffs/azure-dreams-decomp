#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"

#include "slus.h"
#include "town.h"
#include "town/player/state.h"


/* Plays sound 0x511, selects pick_up_direction_frames, and installs update_actor_with_interaction_state with count six. */
void initialize_action_object_with_counter(TownPlayerRecord *player, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    SD_Call(AUDIO_PICK_UP);
    dispatch_selected_entry_if_nonzero(pick_up_direction_frames, player, sprite);
    player->action_callback = update_actor_with_interaction_state;
    player->timer = 6;
}
