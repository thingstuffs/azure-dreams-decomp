#include "common.h"
#include "town/event/object_setup.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/town_object.h"
#include "town/event/object.h"
#include "town/event/state.h"
#include "engine/node.h"
#include "town/event.h"

/* Initialize a town object's update, drawing and sprite frame and give it its state handlers, or leave it idle when
 * there are none. */
void init_optional_object_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite,
                                TownStateHandler *state_handlers) {
    NODE_HEADER(object)->update_callback = dispatch_object_event_or_retire;
    register_node_if_unregistered(object, project_sprite_chain);
    object->roam_range_x = 0;
    object->roam_range_y = 0;
    sprite->frame_entry = NULL;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    if (state_handlers != NULL) {
        object->state_handlers = state_handlers;
        set_actor_motion_and_height_sprite(object, &object->collider.head, position, sprite);
        return;
    }
    object->state_callback = &noop_hook;
}
