#include "town/person.h"
#include "shared/object_node.h"
#include "shared/object_index_slots.h"
#include "town/person/object.h"
#include "town/person/person_object_lifecycle.h"

/*
 * Installs update_object_position_or_cleanup and init_person_object, stores the supplied
 * tables and descriptor, and registers the node in object_index_slots.
 */
void register_object_slot_with_tables(TownObjectRecord *object, s32 person_id, TownStateHandler *state_handlers,
                                      TownIndexedHandler *indexed_handlers, TownAnimationSource **animation_tables,
                                      PersonDescriptor *descriptor) {
    s32 registered_slot;

    NODE_HEADER(object)->update_callback = update_object_position_or_cleanup;
    object->state_callback = init_person_object;
    object->slot = person_id;
    object->state_handlers = state_handlers;
    object->indexed_handlers = indexed_handlers;
    object->animation_tables.lists = animation_tables;
    registered_slot = object->slot;
    object->descriptor = descriptor;
    object_index_slots[registered_slot].node = NODE_HEADER(object);
}
