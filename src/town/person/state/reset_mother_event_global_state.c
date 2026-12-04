#include "common.h"
#include "m2c_compat.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/data.h"


/* Clear mother_event_reset_byte and pass the object to initialize_mother_event_defaults. */
void reset_mother_event_global_state(TownObjectRecord *object) {
    mother_event_reset_byte = 0;
    initialize_mother_event_defaults(object);
}
