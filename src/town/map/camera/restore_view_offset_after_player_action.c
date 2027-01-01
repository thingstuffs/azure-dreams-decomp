#include "common.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"

#include "town/player/effect.h"

/* Once the player leaves the close view actions, put the view offset targets back and hand over to
 * choose_view_offset_for_player_state. */
void restore_view_offset_after_player_action(MapSecondaryCallbackState *view_state) {
    ObjectNodeHeader *player_node = &scene_object_list_anchor;
    TownPlayerRecord *player = NODE_BODY(player_node);

    if ((player_node->update_callback != update_player_on_bicycle) ||
        ((player->action_callback != update_camera_steered_bicycle) &&
         (player->action_callback != update_object_view_transition))) {
        view_state->target_xy.parts.y = 32;
        view_state->target_z = 1024;
        view_state->update_view_target = choose_view_offset_for_player_state;
    }
}
