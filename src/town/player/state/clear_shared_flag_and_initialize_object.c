#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/player/state.h"

#include "town/player/action_initializers.h"
#include "town/player/object.h"

/* Clears town_action_reset_byte before initializing the object transform and handler. */
void clear_action_byte_and_launch_player(TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    town_action_reset_byte[0] = 0;
    launch_player_with_fixed_velocity(player, position, sprite);
}
