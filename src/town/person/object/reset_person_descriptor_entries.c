#include "town/person.h"
#include "shared/object_index_slots.h"
#include "town/person/object.h"
#include "town/system.h"

/* Select descriptor list +0x0C, clear its slot, and start the timed handler. */
void reset_person_descriptor_entries(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *output) {
    initialize_object_entries(object, output, object->descriptor->entries[3]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = run_setup_on_timer_expiry;
    object->timer = 0x15;
}
