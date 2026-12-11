#include "town/player.h"
#include "shared/object_node.h"
#include "common.h"
#include "town/player/initialize_shared_scene_data.h"
#include "shared/game_work.h"
#include "records/Rec_func_80090C68_arg0.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "shared/entity.h"





/* Run follow-up updates if the record value is unchanged and flag 0x80 is set. */
void update_entity_countdown_transition(TownPlayerRecord *record_arg, ObjectPosition *position, SpriteFrameState *sprite) {
    void *saved_action;
    GameWork *state_words;

    state_words = &g_game_work;
    saved_action = record_arg->action_callback;
    dispatch_actor_interaction_actions(record_arg, position, sprite);
    if ((saved_action == record_arg->action_callback) &&
        (state_words->buttons & 0x80)) {
        clear_object_velocity(position);
        sync_collision_motion_xyz(position);
        if (create_item_menu_unless_minigame(&NODE_HEADER(record_arg)->next) != 0) {
            initialize_shared_scene_data(record_arg, position, sprite);
        }
    }
}
