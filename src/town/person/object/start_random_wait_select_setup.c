#include "common.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "shared/town_object.h"
#include "engine/window.h"
#include "shared/entity.h"
#include "town/person/object.h"
#include "town/person.h"
#include "town/data.h"

// Initializes an object with shared data and a generated value scaled in units of 21.
void start_random_wait_select_setup(TownObjectRecord *object, ObjectPosition *unusedArg, SpriteFrameState *initValue) {
    initialize_object_entries(object, initValue, person_random_wait_entries);
    object->state_callback.as_pm = &count_down_and_select_next_setup;
    object->timer = (s16)(((scale_random_by_limit(4) & 0xFFFF) * 0x15) + 0x15);
}
