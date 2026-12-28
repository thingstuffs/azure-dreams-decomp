#include "town/player.h"
#include "shared/object_node.h"
#include "common.h"
#include "town/player/initialize_shared_scene_data.h"
#include "shared/game_work.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "shared/entity.h"
#include "shared/pad_state.h"





/* Handle interaction input; if the action did not change and square is held, stop the player and try to open the item
 * menu. */
void update_player_interactions_and_item_menu(TownPlayerRecord *record_arg, ObjectPosition *position, SpriteFrameState *sprite) {
    void *saved_action;
    GameWork *state_words;

    state_words = &g_game_work;
    saved_action = record_arg->action_callback;
    dispatch_actor_interaction_actions(record_arg, position, sprite);
    if ((saved_action == record_arg->action_callback) &&
        (state_words->buttons & PAD_SQUARE)) {
        clear_object_velocity(position);
        sync_collision_motion_xyz(position);
        if (create_item_menu_unless_minigame(&NODE_HEADER(record_arg)->next) != 0) {
            suspend_player_action(record_arg, position, sprite);
        }
    }
}
