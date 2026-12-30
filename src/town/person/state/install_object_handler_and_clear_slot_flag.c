#include "town/person_callbacks_api.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "town/person/state.h"

/* Gives the person back to its normal handler, run_person_script_motion, and clears its slot's active flag. */
void install_object_handler_and_clear_slot_flag(struct TownObjectRecord *object, struct ObjectPosition *unused_position,
                                                struct SpriteFrameState *unused_sprite) {
    object->handler = run_person_script_motion;
    object_index_slots[object->slot].active = 0;
}
