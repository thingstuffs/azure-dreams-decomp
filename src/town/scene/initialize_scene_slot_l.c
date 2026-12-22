#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 68 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_68(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 68, town_slot_68_state_handlers, town_slot_68_indexed_handlers, town_slot_68_animation_tables, town_slot_68_descriptor);
}
