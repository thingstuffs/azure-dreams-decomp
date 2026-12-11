#include "town/player.h"
#include "shared/object_node.h"
#include "common.h"
#include "town/player/initialize_shared_scene_data.h"
#include "shared/game_work.h"
#include "records/Rec_func_80090C68_arg0.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "shared/entity.h"



extern void init_button_transition_action(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* Updates the record, then handles a flagged action or countdown if its state is unchanged. */
void update_entity_and_handle_flagged_action(TownPlayerRecord *record_arg, ObjectPosition *position, SpriteFrameState *sprite) {
    void *previous_action;
    GameWork *global_state;
    u16 ticks_left;

    global_state = &g_game_work;
    previous_action = record_arg->action_callback;
    dispatch_actor_interaction_actions(record_arg, position, sprite);
    if (previous_action == record_arg->action_callback) {
        if (global_state->buttons & 0x80) {
            clear_object_velocity(position);
            sync_collision_motion_xyz(position);
            if (create_item_menu_unless_minigame(&NODE_HEADER(record_arg)->next) != 0) {
                initialize_shared_scene_data(record_arg, position, sprite);
                return;
            }
        } else {
            ticks_left = record_arg->timer - 1;
            record_arg->timer = ticks_left;
            if ((ticks_left << 0x10) <= 0) {
                init_button_transition_action(record_arg, position, sprite);
            }
        }
    }
}

