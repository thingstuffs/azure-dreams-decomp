#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 11 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_11_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 11, town_slot_11_state_handlers, town_slot_11_indexed_handlers, town_slot_11_animation_tables, town_slot_11_descriptor);
}
