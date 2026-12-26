#include "town/person_callbacks_api.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "town/person/state.h"

/* Set the object's data pointer and clear its indexed table entry's flag. */
void install_object_handler_and_clear_slot_flag(struct TownObjectRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    object->handler = dispatch_record_handler;
    object_index_slots[object->slot].active = 0;
}
