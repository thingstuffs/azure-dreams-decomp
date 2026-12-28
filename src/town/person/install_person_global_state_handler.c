#include "common.h"
#include "town/person.h"
#include "town/person/state.h"

void install_person_global_state_handler(TownObjectRecord *object) {
    object->state_callback = &restore_person_heading_and_position;
}
