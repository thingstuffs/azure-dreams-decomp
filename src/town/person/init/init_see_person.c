#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers See with the tables shared by Jacof, See and the boy. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_see_person(TownObjectRecord *object, ObjectPosition *unused_position,
                     struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_SEE, jacof_see_boy_state_handlers,
                                     jacof_see_boy_script_action_handlers, jacof_see_boy_animation_lists,
                                     jacof_see_boy_descriptor);
}
