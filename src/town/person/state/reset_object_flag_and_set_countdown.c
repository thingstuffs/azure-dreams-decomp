#include "common.h"
#include "m2c_compat.h"
#include "town/person/state.h"
#include "town/data.h"


/* Clears person_slot_reset_byte and sets origin_heading to 0x400. */
void reset_person_slot_flag_and_angle(TownObjectRecord *object) {
    person_slot_reset_byte = 0;
    object->origin_heading = 0x400;
}
