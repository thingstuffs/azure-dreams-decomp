#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/scene.h"


/*
 * Registers the object in scene slot 16 using the four local setup tables and sets the context
 * halfword at offset 0x12 to 0x40.
 */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_16(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    register_object_slot_with_tables(object, 16, town_scene_slot_16_state_handlers, town_scene_slot_16_indexed_handlers, town_scene_slot_16_animation_tables, town_scene_slot_16_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
