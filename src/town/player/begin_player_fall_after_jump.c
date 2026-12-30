#include "common.h"
#include "town/player.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Install the airborne handler and clear the player timer. */
void begin_player_fall_after_jump(TownPlayerRecord *player, ObjectPosition *unused_position,
                                  SpriteFrameState *unused_sprite) {
    player->action_callback = update_player_fall_until_landing;
    player->timer = 0;
}
