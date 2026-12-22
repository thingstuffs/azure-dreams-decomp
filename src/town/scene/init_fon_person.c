#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 15 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_fon_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 15, fon_state_handlers, fon_script_action_handlers, fon_animation_lists, fon_descriptor);
}
