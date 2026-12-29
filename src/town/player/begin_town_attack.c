#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_object.h"
#include "slus.h"
#include "town/player.h"
#include "town/data.h"

#include "shared/sprite_frame_state.h"
#include "town/player/position_handlers.h"

/* Starts the attack in the town: its sound, its frames, and the ground movement with its timer at 12. The routine
 * named here is the one source of the wind-up and of the attack; this file is linked with the copy for the attack,
 * update_town_attack. */
void begin_town_attack(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    SD_Call(AUDIO_ATTACK_OR_REACTION);
    dispatch_selected_entry_if_nonzero(attack_direction_frames, player, sprite);
    player->action_callback = update_timed_ground_action;
    player->timer = 0xC;
}
