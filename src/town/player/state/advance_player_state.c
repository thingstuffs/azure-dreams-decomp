#include "common.h"
#include "shared/entity.h"
#include "town/player/scene_action_setup.h"
#include "town/player.h"
#include "town/player/record.h"
#include "town/player/state.h"

/* Advances and refreshes the state, then processes it when its increment is nonnegative. */
void advance_rise_to_apex(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += position->velocity_z.v;
    add_vertical_gravity(position);
    if (position->velocity_z.v >= 0) {
        start_player_fall(player, position, sprite);
    }
}
