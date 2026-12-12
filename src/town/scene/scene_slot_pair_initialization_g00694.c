/* Scene slot pair initialization.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800D784C, PD:town/engine:800D7854, PD:town/engine:800D787C, PD:town/engine:800D7880.
 */
#include "town/scene/slot_initializers.h"
#include "town/scene/scene_slot_pair_initialization_g00694.h"
#include "shared/sprite_frame_state.h"
#include "town/scene.h"
#include "town/person/object.h"

/*
 * Registers the object in scene slot 41 using the four local setup tables and sets the context
 * halfword at offset 0x12 to 0x40.
 */
void initialize_scene_slot_41(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 41, town_slots_41_42_state_handlers, town_slots_41_42_indexed_handlers, town_slots_41_42_animation_tables, town_slots_41_42_descriptor);
    context->clut = 0x40;
}

/*
 * Registers the object in scene slot 42 using the four local setup tables and sets the context
 * halfword at offset 0x12 to 0x40.
 */
void initialize_scene_slot_42(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 42, town_slots_41_42_state_handlers, town_slots_41_42_indexed_handlers, town_slots_41_42_animation_tables, town_slots_41_42_descriptor);
    context->clut = 0x40;
}
