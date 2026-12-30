#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers Wreath with Mother's handlers, animations and descriptor. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_wreath_person(TownObjectRecord *object, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_WREATH, mother_state_handlers, mother_script_action_handlers,
                                     mother_animation_lists, mother_descriptor);
}
