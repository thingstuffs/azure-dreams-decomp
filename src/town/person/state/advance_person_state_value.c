#include "town/person/state_callbacks_api.h"
#include "common.h"
#include "town/person/motion.h"
#include "town/person/state.h"

/* Update the state from its value and countdown, advancing unk72 until timeout. */
void advance_person_state_value(TownObjectRecord *object) {
    u16 timer;

    if (object->unk_90 < 100) {
        object->state_callback = move_person_toward_sample;
    }
    object->timer--;
    if ((s16) object->timer < 0) {
        object->state_callback = update_person_countdown_state;
        object->timer = 20;
        return;
    }
    object->heading += 0x200;
}
