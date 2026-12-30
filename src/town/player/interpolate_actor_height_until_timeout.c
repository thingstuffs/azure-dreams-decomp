#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/player/action_initializers.h"
#include "town/player.h"
#include "town/player/position.h"

/* Move the player's Z evenly toward move_target_z over the timer, then stop the player there and return to
 * standing. */
void interpolate_actor_height_until_timeout(TownPlayerRecord *player, ObjectPosition *position,
                                            struct SpriteFrameState *sprite) {
    s32 target_pos;
    s16 ticks_left;

    resolve_collision_axis_order(position);
    ticks_left = player->timer - 1;
    target_pos = player->move_target_z << 16;
    player->timer = ticks_left;
    if (ticks_left <= 0) {
        position->velocity_x.v = 0;
        position->velocity_y.v = 0;
        position->velocity_z.v = 0;
        position->z.v = player->move_target_z << 16;
        start_player_standing(player, position, sprite);
        return;
    }
    position->velocity_z.v =
        (target_pos - position->z.v) /
        ticks_left;
}
