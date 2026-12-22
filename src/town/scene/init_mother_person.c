#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 4 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_mother_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 4, mother_state_handlers, mother_script_action_handlers, mother_animation_lists, mother_descriptor);
}
