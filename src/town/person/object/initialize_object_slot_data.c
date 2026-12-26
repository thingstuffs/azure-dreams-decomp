#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person/object_slots.h"
#include "town/person/actor_data_references_g00663.h"
#include "town/person.h"
#include "town/person/object.h"


#include "town/data.h"

/* Initialize TOWN_PERSON_FUR and set its data pointers. */
void init_fur_person(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_FUR, fur_state_handlers, fur_script_action_handlers, fur_animation_lists,
                  fur_descriptor);
    set_object_referenced_data_pointers(object, position, sprite);
}
