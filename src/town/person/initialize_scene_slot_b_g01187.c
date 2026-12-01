/* Initialize scene slot b.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - PD:town/engine:800D6824, PD:town/engine:800D682C, PD:town/engine:800D6854, PD:town/engine:800D6858.
 */
#include "town/person/slot_callbacks.h"
#include "town/person/initialize_scene_slot_b_g01187.h"
#include "shared/sprite_frame_state.h"

/* Registers the object in scene slot 46 using the four local setup tables. */
void initialize_scene_slot_46(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 46, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 38 using the four local setup tables. */
void initialize_scene_slot_38(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 38, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 30 using the four local setup tables. */
void initialize_scene_slot_30(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 30, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 57 using the four local setup tables. */
void initialize_scene_slot_57_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 57, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 62 using the four local setup tables. */
void initialize_scene_slot_62_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 62, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 24 using the four local setup tables. */
void initialize_scene_slot_24(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 24, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/*
 * Configures scene slot 25 with the four local tables, stores 0x240 in render halfword 9, and
 * clears flag 0x100 in halfword 10.
 */
void configure_actor_slot_25_and_render_state(TownObjectRecord *context, ObjectPosition *unused, struct SpriteFrameState *stateWords) {
    register_object_slot_with_tables(context, 0x19, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c,
                  scene_slot_b_value_80);
    stateWords->clut = 0x240;
    stateWords->flags &= ~0x100;
}

/* Registers the object in scene slot 69 using the four local setup tables. */
void initialize_scene_slot_69(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 69, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}
