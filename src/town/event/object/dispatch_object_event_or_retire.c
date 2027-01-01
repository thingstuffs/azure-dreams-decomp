#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_links.h"
#include "shared/town_object.h"
#include "town/scene/object.h"
#include "town/event/object.h"
#include "town/menu.h"
#include "town/player/state.h"
#include "town/player/state_fields.h"
#include "engine/node.h"
#include "town/scene/list_setup.h"

/* Retire the object if its spawn or view check fails. Otherwise run its state callback and clamp its position only
 * if it survives. */
void dispatch_object_event_or_retire(TownObjectRecord *object, ObjectPosition *position,
                                     struct SpriteFrameState *sprite) {
    void (*update)(TownObjectRecord *, TownObjectRecord *, ObjectPosition *, struct SpriteFrameState *);
    TownSpawnEntry *spawn_entry;

    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        unlink_scene_list_node(&object->collider.head);
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }
    update = object->state_callback;
    update(object, object, position, sprite);
    if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
        set_collider_flags_from_hit_sides(clamp_xy_and_stop_blocked_motion(position), object);
    }
}
