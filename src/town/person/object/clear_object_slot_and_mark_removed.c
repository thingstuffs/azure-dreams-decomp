#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/object_flags.h"
#include "shared/town_object.h"
#include "shared/object_node.h"
#include "town/person/object.h"

/* Clears the object slot and sets the object and global removal flags. */
void clear_object_slot_and_mark_removed(TownObjectRecord *object) {
    s32 slot = object->slot;

    object_index_slots[slot].node = NULL;
    NODE_MARK_REMOVE(object);
}
