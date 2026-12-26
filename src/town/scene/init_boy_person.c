#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"
#include "town/person/object.h"


/* Registers the object as TOWN_PERSON_BOY with the setup tables of TOWN_PERSON_JACOF. */
void init_boy_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_BOY, slot_31_first_registration_table, slot_31_second_registration_table, slot_31_first_source_table, slot_31_second_source_table);
}
