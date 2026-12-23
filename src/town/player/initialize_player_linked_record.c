#include "town/player/position.h"
#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player.h"
#include "town/player/state.h"






/* Set up the object using its linked record and assign its next handler. */
void initialize_player_linked_record(TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[8], player, sprite);
    player->sub_callback = &advance_player_position;
}
