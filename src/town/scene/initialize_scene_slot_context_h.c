#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 59 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_59_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 59, slot_31_first_registration_table, slot_31_second_registration_table, slot_31_first_source_table, slot_31_second_source_table);
}
