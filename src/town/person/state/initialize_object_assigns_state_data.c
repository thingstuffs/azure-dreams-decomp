#include "common.h"
#include "shared/town_object.h"
#include "town/person/state.h"

#include "town/person/object/initialize_object_entries_api.h"                /* extern */
#include "town/person/state_updates.h"
#include "engine/window.h"
#include "town/person/object.h"


/* Initializes the object, assigns its state data, and sets a value in multiples of 21. */
void initialize_object_assigns_state_data(TownObjectRecord *object, ObjectPosition *unusedArg, SpriteFrameState *initializationArg) {
    initialize_object_entries((object), initializationArg, *object->animation_tables.as_pps32);
    object->state_callback.as_pm = &wait_then_choose_direction;
    object->timer = (s16) (((scale_random_by_limit(4) & 0xFFFF) * 0x15) + 0x15);
}
