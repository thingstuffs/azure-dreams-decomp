#include "shared/town_handler.h"
#include "common.h"
#include "town/player/record.h"
#include "shared/town_object.h"

#include "slus.h"
#include "town.h"
#include "town/player/action_initializers.h"
#include "shared/sprite_frame_state.h"
#include "town/player/position.h"

/* Plays the action sound, selects linked_position_direction_frames and installs follow_linked_position_until_timeout with count 30. */
void init_linked_position_action(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
    SD_Call(AUDIO_HATCH_TURN);
    dispatch_selected_entry_if_nonzero(linked_position_direction_frames, player, sprite);
    player->action_callback = follow_linked_position_until_timeout;
    player->timer = 30;
}
