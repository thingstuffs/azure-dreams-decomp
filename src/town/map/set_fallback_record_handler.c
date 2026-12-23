#include "common.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"

#include "town/player/effect.h"

/* Set the record parameters and handler when the global handlers do not match. */
void set_fallback_record_handler(MapSecondaryCallbackState *state) {
    ObjectNodeHeader *base = &scene_object_list_anchor;
    TownPlayerRecord *player = NODE_BODY(base);

    if ((base->update_callback != update_effect_record_and_dispatch) ||
        ((player->action_callback != update_actor_movement_and_actions) &&
         (player->action_callback != update_object_view_transition))) {
        state->current_y = 0x20;
        state->current_z = 0x400;
        state->select_title = select_title_object_handler;
    }
}
