/* Actor slot render state. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800D5DD4, PD:town/engine:800D5DDC, PD:town/engine:800D5E04, PD:town/engine:800D5E08. */
#include "town/person/slot_callbacks.h"
#include "town/person/actor_slot_render_state_g00667.h"
#include "shared/sprite_frame_state.h"

/* Registers the object in scene slot 53 using the four local setup tables. */
void initialize_scene_slot_53(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 53, D_800D5E04, D_800D5E08, D_800D5DD4, D_800D5DDC);
}

/* Registers the object in scene slot 55 using the four local setup tables. */
void initialize_scene_slot_55(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 55, D_800D5E04, D_800D5E08, D_800D5DD4, D_800D5DDC);
}

/* Registers the object in scene slot 49 using the four local setup tables. */
void init_gambler_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 49, D_800D5E04, D_800D5E08, D_800D5DD4, D_800D5DDC);
}

/*
 * Configures scene slot 28 with the four local tables, stores 0x240 in render halfword 9, and
 * clears flag 0x100 in halfword 10.
 */
void configure_actor_slot_28_and_render_state(TownObjectRecord *context, ObjectPosition *unused, struct SpriteFrameState *stateWords) {
    register_object_slot_with_tables(context, 0x1C, (s32)D_800D5E04, (s32)D_800D5E08, (s32)D_800D5DD4,
                  (s32)D_800D5DDC);
    stateWords->clut = 0x240;
    stateWords->flags &= ~0x100;
}
