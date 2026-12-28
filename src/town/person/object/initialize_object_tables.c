#include "common.h"
#include "town/person/state_updates.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object.h"
#include "town/data.h"

/* Give the person the table-init handlers, animations and descriptor; its normal setup is applied when the first
 * animation ends. */
void initialize_object_tables(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    object_index_slots[object->slot].motion_id = 0;
    object->state_handlers = person_table_init_state_handlers;
    object->indexed_handlers = person_table_init_indexed_handlers;
    object->animation_tables.lists = person_table_init_animation_tables;
    object->descriptor = &person_table_init_descriptor;
    set_direction_animations(object, sprite, person_table_init_entries);
    object->handler = dispatch_status_triggered_update;
}
