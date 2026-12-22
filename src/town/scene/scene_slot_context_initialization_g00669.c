/* Scene slot context initialization. */
#include "town/scene/slot_initializers.h"
#include "town/scene/scene_slot_context_initialization_g00669.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Registers the object in scene slot 41 using the four local setup tables. */
void initialize_scene_slot_41_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 41, town_slots_41_42_context_state_handlers, town_slots_41_42_context_indexed_handlers, town_slots_41_42_context_animation_tables, town_slots_41_42_context_descriptor);
}

/* Registers the object in scene slot 42 using the four local setup tables. */
void initialize_scene_slot_42_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 42, town_slots_41_42_context_state_handlers, town_slots_41_42_context_indexed_handlers, town_slots_41_42_context_animation_tables, town_slots_41_42_context_descriptor);
}
