#include "common.h"
#include "town/person/state.h"


/* Move the object on to its next phase. */
void increment_flag_object_counter(TownObjectRecord *object) {
    object->phase++;
}
