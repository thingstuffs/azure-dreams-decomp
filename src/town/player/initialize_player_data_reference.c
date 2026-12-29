#include "common.h"
#include "town/player.h"
#include "shared/entity.h"
#include "town/player/scene_action_setup.h"
#include "town/player/state.h"

/* Sends the player upward at 10 units per update and installs advance_rise_to_apex. */
void begin_player_upward_motion(TownPlayerRecord *player, ObjectPosition *position) {
    player->sub_callback = &advance_rise_to_apex;
    position->velocity_z.v = -10 * 0x10000;
}
