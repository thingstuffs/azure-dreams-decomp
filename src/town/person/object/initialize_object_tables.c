#include "common.h"
#include "town/person/state_updates.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object.h"
#include "town/data.h"

/* Initialize the object tables and clear its indexed status byte. */
void initialize_object_tables(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    object_index_slots[object->slot].motion_id = 0;
    object->state_handlers = person_table_init_state_handlers;
    object->indexed_handlers = person_table_init_indexed_handlers;
    object->animation_tables.lists = person_table_init_animation_tables;
    object->descriptor = &person_table_init_descriptor;
    initialize_object_entries(object, sprite, person_table_init_entries);
    object->handler = dispatch_status_triggered_update;
}
