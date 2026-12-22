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



   /* the 0x2 bytes before arg0 in dispatch_object_event_or_retire, addressed as arg0[-1] */


/* Dispatches an object event or cleans up the object when the event check succeeds. */
void dispatch_object_event_or_retire(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite)
{
    ObjectPosition *saved_position = position;
    struct SpriteFrameState *saved_sprite = sprite;
    void (*update)(TownObjectRecord *, TownObjectRecord *, ObjectPosition *, struct SpriteFrameState *);
    TownSpawnEntry *spawn_entry;

    if (classify_object_against_bounds(object, position) != 0) {
        unlink_scene_list_node(object);
        spawn_entry = object->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_HEADER(object)->flags =
            (u16)(NODE_HEADER(object)->flags | NODE_REMOVE);
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        return;
    }
    update = object->state_callback;
    update(object, object, saved_position, saved_sprite);
    if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
        set_state_bytes_from_flags(update_object_and_clear_status_fields(saved_position), object);
    }
}
