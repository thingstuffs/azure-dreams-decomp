#include "common.h"
#include "town/person/state_updates.h"
#include "town/person.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "town/person/state.h"



/* Clear the record's indexed flag and set its state pointer. */
void schedule_person_reset_after_animation(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    object_index_slots[object->slot].motion_id = 0;
    object->handler = &dispatch_status_triggered_update;
}
