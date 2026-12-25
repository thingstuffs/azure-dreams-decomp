#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 27 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_27(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 27, town_slot_27_state_handlers, town_slot_27_indexed_handlers, town_slot_27_animation_tables, town_slot_27_descriptor);
}
