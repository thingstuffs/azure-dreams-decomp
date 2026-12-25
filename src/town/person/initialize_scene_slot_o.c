#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"


/*
 * Registers the object in scene slot 47 using the four local setup tables and sets the context
 * halfword at offset 0x12 to 0x40.
 */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_47(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    register_object_slot_with_tables(object, 47, town_slot_47_state_handlers, town_slot_47_indexed_handlers, town_slot_47_animation_tables, town_slot_47_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
