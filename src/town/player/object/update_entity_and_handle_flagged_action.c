#include "town/player/action_initializers.h"
#include "town/player.h"
#include "shared/object_node.h"
#include "common.h"
#include "town/player/initialize_shared_scene_data.h"
#include "shared/game_work.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "shared/entity.h"
#include "shared/pad_state.h"

/* Standing player: unless another action starts, Square tries to open the item menu, else the timer runs down to
 * init_button_transition_action. */
void update_standing_player_and_item_menu(TownPlayerRecord *record_arg, ObjectPosition *position, SpriteFrameState *sprite) {
    void *previous_action;
    GameWork *global_state;

    global_state = &g_game_work;
    previous_action = record_arg->action_callback;
    dispatch_actor_interaction_actions(record_arg, position, sprite);
    if (previous_action == record_arg->action_callback) {
        if (global_state->buttons & PAD_SQUARE) {
            clear_object_velocity(position);
            sync_collision_motion_xyz(position);
            if (create_item_menu_unless_minigame(&NODE_HEADER(record_arg)->next) != 0) {
                suspend_player_action(record_arg, position, sprite);
                return;
            }
        } else {
            record_arg->timer--;
            if (record_arg->timer <= 0) {
                init_button_transition_action(record_arg, position, sprite);
            }
        }
    }
}

