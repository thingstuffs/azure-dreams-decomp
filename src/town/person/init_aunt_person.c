#include "common.h"
#include "town/person.h"






/* Registers the object in scene slot 45 using the four local setup tables. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_45_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 45, town_slot_45_shared_state_handlers, town_slot_45_shared_indexed_handlers, town_slot_45_shared_animation_tables, town_slot_45_shared_descriptor);
}
