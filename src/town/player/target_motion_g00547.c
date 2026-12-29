/* Move player motion toward target coordinates. */
#include "town/player/target_motion_g00547.h"
#include "town/player.h"
#include "town/player/object.h"
#include "town/player/record.h"
#include "shared/direction.h"

/* Move the object toward its target and advance the state when the timer expires. */
void move_player_toward_target(TownPlayerRecord *player, ObjectPosition *motion) {
    motion->velocity_z.v = (player_target_position.z.v - motion->z.v) / 2;
    player->timer--;
    if (player->timer < 0) {
        motion->z.v = player_target_position.z.v;
        clear_object_velocity(motion);
        player->timer = 0xA;
        player->sub_callback = &approach_player_target_position;
    }
}

/* Spins the player while easing toward the target X and Y; when the timer ends, snaps there and lets the player
 * fall. */
void approach_player_target_position(TownPlayerRecord *player, ObjectPosition *motion)
{
    player->facing += ANGLE_STEP;
    motion->velocity_x.v =
        (player_target_position.x.v - motion->x.v) / 2;
    motion->velocity_y.v =
        (player_target_position.y.v - motion->y.v) / 2;
    player->timer--;
    if (player->timer < 0) {
        motion->x.v = player_target_position.x.v;
        motion->y.v = player_target_position.y.v;
        clear_object_velocity(motion);
        player->sub_callback = update_falling_actor_and_handle_ground;
        player->facing = 0;
    }
}
