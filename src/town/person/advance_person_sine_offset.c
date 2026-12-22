#include "common.h"
#include "sdk/libgte.h"
#include "town/person/lookup_motion.h"
#include "town/person.h"



/* Advances the stored value by 0xCC and returns the helper result divided by 384. */
s32 advance_person_sine_offset(TownObjectRecord *object) {
    u16 updated_value;

    updated_value = object->sequence_step + 0xCC;
    object->sequence_step = updated_value;
    return (s16) (rsin((s16) updated_value) / 384);
}
