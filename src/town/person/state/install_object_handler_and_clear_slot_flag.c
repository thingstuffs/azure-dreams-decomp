#include "town/person_callbacks_api.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"

struct TownObjectRecord;

/* Set the object's data pointer and clear its indexed table entry's flag. */
void install_object_handler_and_clear_slot_flag(struct TownObjectRecord *object) {
    object->handler = dispatch_record_handler;
    object_index_slots[object->slot].active = 0;
}
