#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "town/map/position.h"
#include "town/map/state.h"
#include "town/menu.h"
#include "town/map.h"


/* Process object state results or invoke the fallback callback. */
void run_prop_callback_or_retire(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 state;
    void (*callback)(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

    state = classify_record_by_state_and_position(object, position);
    if (state == 1) {
        write_map_mod_square(0x1B, 0x1C, 0x1D, 0x1E, position);
        if (object->spawn_entry != 0) {
            object->spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }
    if (state == 2) {
        unlink_node_if_registered(object);
        return;
    }
    register_node_if_unregistered(object, (draw_linked_shaded_quad_rings));
    callback = object->state_callback;
    if (callback != 0) {
        callback(object, position, sprite);
    }
}
