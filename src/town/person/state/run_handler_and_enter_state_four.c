#include "town/person/object.h"
#include "common.h"
#include "shared/town_object.h"
#include "town/person/state.h"
#include "town/data.h"

/* Call start_person_counted_jump_b, clear person_slot_reset_byte and set work_90 to 4. */
void run_handler_and_enter_state_four(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    start_person_counted_jump_b(object, position, sprite);
    person_slot_reset_byte = 0;
    object->work_90 = 4;
}
