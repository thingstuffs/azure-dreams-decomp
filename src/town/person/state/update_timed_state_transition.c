#include "town.h"
#include "common.h"
#include "town/person.h"
#include "town/person/motion.h"

/* Changes the handler below value 100 and on timer expiry; otherwise turns field +0x72 by -0x400. */
void update_timed_state_transition(TownObjectRecord *object) {
    u16 timer;

    if (object->unk_90 < 100) {
        object->state_callback = move_person_toward_sample;
    }
    object->timer--;
    if ((s16) object->timer < 0) {
        object->state_callback = update_person_coordinates;
        object->timer = 150;
        return;
    }
    object->heading -= 0x400;
}
