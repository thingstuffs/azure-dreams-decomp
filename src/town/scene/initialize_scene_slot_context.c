#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 1 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_1_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 1, town_slot_1_state_handlers, town_slot_1_indexed_handlers, town_slot_1_animation_tables, town_slot_1_descriptor);
}
