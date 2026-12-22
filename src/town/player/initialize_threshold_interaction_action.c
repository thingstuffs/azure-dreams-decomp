#include "common.h"
#include "town/player.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Install the airborne handler and clear the player timer. */
void initialize_threshold_interaction_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    player->action_callback = update_airborne_object_with_land_timer;
    player->timer = 0;
}
