/* Check ground height and jump input. If the action stays the same, releasing Circle returns the player to standing. */
#include "town/player/input/ground_actions_while_holding_circle.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/pad_state.h"
#include "town/player/begin_town_player_actions.h"
#include "town/player/action_initializers.h"
#include "town/map/surface_queries.h"

/* Player update: moves over the ground, starting a fall off a drop, starts an action on Triangle and records a held
 * direction. */
void update_actor_ground_and_input(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 ground_height;
    GameWork *input_state = &g_game_work;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    ground_height = query_capped_surface_height(position, &position_query_scratch);
    if ((ground_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            init_action_object(player, position, sprite);
            return;
        }
    } else {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            set_height_and_slope_velocity(position, ground_height, &position_query_scratch);
        }
    }
    if (input_state->controller.pressed & PAD_TRIANGLE) {
        begin_town_player_jump(player, position, sprite);
        return;
    }
    if (input_state->controller.held & PAD_DIRECTIONS) {
        store_input_angle(player);
    }
}

/* Runs the ground and input update; if the action stays, ends it when Circle is up, or starts the input fallback when
 * the player is not moving. */
void update_player_until_circle_release_or_stop(TownPlayerRecord *player, ObjectPosition *position,
                                                SpriteFrameState *sprite) {
    void (*previous_action)();
    GameWork *game_work = &g_game_work;

    previous_action = player->action_callback;
    update_actor_ground_and_input(player, (position), sprite);

    if (previous_action == player->action_callback) {
        if (!(game_work->controller.held & PAD_CIRCLE)) {
            start_player_standing(player, position, sprite);
            return;
        }

        if ((position->velocity_x.v == 0) &&
            (position->velocity_y.v == 0)) {
            start_player_standing_while_circle_held(player, position, sprite);
        }
    }
}

/* Updates ground and input; if that left the action unchanged and circle is not held, calls
 * start_player_standing. */
void update_player_until_circle_release(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *game_work;
    void (*old_action)();

    game_work = &g_game_work;
    old_action = player->action_callback;
    update_actor_ground_and_input(player, (position), sprite);
    if ((old_action == player->action_callback) && !(game_work->controller.held & PAD_CIRCLE)) {
        start_player_standing(player, position, sprite);
    }
}
