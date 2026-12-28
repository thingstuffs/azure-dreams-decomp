#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_index_slots.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "town/menu/position_callbacks_api.h"
#include "shared/position_views.h"
#include "sdk/libgte.h"
#include "town/menu.h"
#include "engine/node.h"



/* Moves the object to its linked object, offset along that one's heading and 32 units above; or retires it, marking
 * its spawn entry inactive, once its spawn flag or the window rules it out. */
void follow_linked_position_or_retire(TownObjectRecord *object, ObjectPosition *out_position)
{
    s32 x_offset;
    s32 y_offset;
    TownSpawnEntry *spawn_entry;
    u8 link_id;
    u8 link_index;
    ObjectNodeHeader *linked_record;
    TownObjectRecord *linked_entity;
    ObjectPosition *linked_position;

    link_id = object->slot;
    link_index = link_id & 0xFF;
    if (classify_object_by_spawn_flags_and_window(object, out_position) != 0) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    if (link_index != 0) {
        linked_record = object_index_slots[link_index].node;
        linked_entity = NODE_BODY(linked_record);
        if (linked_record != 0) {
            linked_position = linked_record->position;
            x_offset = rsin(linked_entity->heading);
            out_position->x.w.i =
                linked_position->x.w.i + (x_offset / 256);

            y_offset = rcos(linked_entity->heading);
            out_position->y.w.i =
                linked_position->y.w.i + (y_offset / 256);
            out_position->z.w.i = linked_position->z.w.i - 0x20;
        }
    }
}
