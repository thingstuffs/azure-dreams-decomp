#include "common.h"
#include "m2c_compat.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_effect_views.h"


   /* arg1 in initialize_timed_scale_object */

#include "town/system/clear_object_status_and_dispatch_target_api.h"
#include "town/menu/object.h"
#include "engine/node.h"
#include "town/menu.h"
#include "town/system.h"

extern M2C_UNK timed_scale_object_sprite_sources;

/* Initialize the object and reset its state before completing setup. */
void initialize_timed_scale_object(TownObjectRecord *object, ObjectPosition *state, struct SpriteFrameState *context) {
    NODE_HEADER(object)->update_callback = &run_record_handler_if_active;
    clear_object_status_and_dispatch_target(object, context, (int)(&timed_scale_object_sprite_sources), 0);
    register_node_if_unregistered(object, project_sprite_chain);
    state->z.w.i = 0;
    initialize_randomized_scale_timer(object, state, context);
}
