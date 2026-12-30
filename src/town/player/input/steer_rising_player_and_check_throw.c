#include "shared/town_handler.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/game_work.h"
#include "town.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/input.h"
#include "town/scene/collision.h"
#include "shared/pad_state.h"

/* Steers the player with gravity: Cross starts begin_airborne_player_action; without it, when not rising,
 * begin_town_player_fall follows. */
void steer_rising_player_and_check_throw(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *input = &g_game_work;

    resolve_collision_axis_order(position);
    store_input_angle(player);
    accelerate_toward_input_with_speed_cap(position);

    if (town_actor_control.collider.contact_counts[CONTACT_MIN_Z] != 0) {
        position->velocity_z.v = 0;
        copy_z_to_collision_motion(position);
    } else {
        add_vertical_gravity(position);
    }

    if (input->controller.pressed & PAD_CROSS) {
        begin_airborne_player_action(player, position, sprite);
        return;
    }

    if (position->velocity_z.v >= 0) {
        begin_town_player_fall(player, position, sprite);
    }
}
