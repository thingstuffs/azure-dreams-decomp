/* Scene slot initialization.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800D5E0C, PD:town/engine:800D5E14, PD:town/engine:800D5E3C, PD:town/engine:800D5E40.
 */
#include "town/scene/slot_initializers.h"
#include "town/scene/scene_slot_initialization_g00668.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Registers the object in scene slot 52 using the four local setup tables. */
void initialize_scene_slot_52_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 52, town_slots_52_54_56_state_handlers, town_slots_52_54_56_indexed_handlers, town_slots_52_54_56_animation_tables, town_slots_52_54_56_descriptor);
}

/* Registers the object in scene slot 54 using the four local setup tables. */
void initialize_scene_slot_54(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 54, town_slots_52_54_56_state_handlers, town_slots_52_54_56_indexed_handlers, town_slots_52_54_56_animation_tables, town_slots_52_54_56_descriptor);
}

/* Registers the object in scene slot 56 using the four local setup tables. */
void initialize_scene_slot_56(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 56, town_slots_52_54_56_state_handlers, town_slots_52_54_56_indexed_handlers, town_slots_52_54_56_animation_tables, town_slots_52_54_56_descriptor);
}
