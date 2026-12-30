#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"
#include "town/person/object.h"
#include "town/scene/object_slots.h"

/* Registers the object as TOWN_PERSON_BOY with the setup tables of TOWN_PERSON_JACOF. */
void init_boy_person(TownObjectRecord *object, ObjectPosition *unused_position,
                     struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_BOY, jacof_see_boy_state_handlers,
                                     jacof_see_boy_script_action_handlers, jacof_see_boy_animation_lists,
                                     jacof_see_boy_descriptor);
}
