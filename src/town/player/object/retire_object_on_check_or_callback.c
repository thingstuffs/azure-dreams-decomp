#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "town/menu.h"
#include "town/player/object.h"
#include "town/scene/object.h"
#include "town/scene/list_setup.h"

typedef void (*S_800A9590_Callback)(TownObjectRecord *, TownObjectRecord *, ObjectPosition *,
                                    struct SpriteFrameState *);

/* If spawn flags or the view test rule the object out, unlink it from the scene and drawing, deactivate any spawn
 * entry and mark it for removal. Otherwise run its callback if present. */
void retire_object_on_check_or_callback(TownObjectRecord *body, ObjectPosition *position,
                                        struct SpriteFrameState *sprite) {
    TownSpawnEntry *spawn_entry;
    S_800A9590_Callback callback;

    if (classify_object_by_spawn_flags_and_window(body, position) != TOWN_BOUNDS_KEEP) {
        unlink_scene_list_node(&body->collider.head);
        spawn_entry = body->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(body);
        NODE_MARK_REMOVE(body);
        return;
    }
    callback = body->state_callback;
    if (callback != NULL) {
        callback(body, body, position, sprite);
    }
}
