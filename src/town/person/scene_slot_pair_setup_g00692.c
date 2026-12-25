/* scene slot pair setup. */
#include "town/person/slot_callbacks.h"
#include "town/person/scene_slot_pair_setup_g00692.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"

/* Registers the object in scene slot 83 with shared tables and sets the sprite palette to 0x40. */
void initialize_scene_slot_83(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    register_object_slot_with_tables(object, 83, town_slots_83_84_state_handlers, town_slots_83_84_indexed_handlers, town_slots_83_84_animation_tables, town_slots_83_84_descriptor);
    sprite->clut = CLUT_ROWS(1);
}

/* Registers the object in scene slot 84 with shared tables and sets the sprite palette to 0x40. */
void initialize_scene_slot_84(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    register_object_slot_with_tables(object, 84, town_slots_83_84_state_handlers, town_slots_83_84_indexed_handlers, town_slots_83_84_animation_tables, town_slots_83_84_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
