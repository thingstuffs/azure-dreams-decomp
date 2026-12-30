#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "town/map/position.h"
#include "town/map/state.h"
#include "town/menu.h"
#include "town/map.h"

/* Prop update: on check result 1 change the map square and retire the prop, on 2 stop drawing it, else draw it and
 * run its callback. */
void run_prop_callback_or_retire(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 bounds_class;
    void (*callback)(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

    bounds_class = classify_town_object_by_flag_and_view(object, position);
    if (bounds_class == TOWN_BOUNDS_SPAWN_DISABLED) {
        write_map_mod_square(0x1B, 0x1C, 0x1D, 0x1E, position);
        if (object->spawn_entry != NULL) {
            object->spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }
    if (bounds_class == TOWN_BOUNDS_OUT_OF_VIEW) {
        unlink_node_if_registered(object);
        return;
    }
    register_node_if_unregistered(object, (draw_linked_shaded_quad_rings));
    callback = object->state_callback;
    if (callback != NULL) {
        callback(object, position, sprite);
    }
}
