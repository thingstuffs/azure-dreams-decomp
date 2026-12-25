/* scene slot pair offsets. */
#include "town/person/slot_callbacks.h"
#include "town/person/scene_slot_pair_offsets_g00693.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"

/* Registers the object in scene slot 62 with shared tables and sets the sprite palette to 0x40. */
void initialize_scene_slot_62(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    register_object_slot_with_tables(object, 62, town_slots_57_62_state_handlers, town_slots_57_62_indexed_handlers, town_slots_57_62_animation_tables, town_slots_57_62_descriptor);
    sprite->clut = CLUT_ROWS(1);
}

/* Registers the object in scene slot 57 with shared tables and sets the sprite palette to 0x40. */
void initialize_scene_slot_57(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    register_object_slot_with_tables(object, 57, town_slots_57_62_state_handlers, town_slots_57_62_indexed_handlers, town_slots_57_62_animation_tables, town_slots_57_62_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
