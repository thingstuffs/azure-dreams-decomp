#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/scene/motion.h"
#include "town/person/object.h"


/* Registers the object in scene slot 45 with its tables and sets the sprite palette to 0x40. */
void initialize_scene_slot_45(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    register_object_slot_with_tables(object, 45, town_scene_slot_45_state_handlers, town_scene_slot_45_indexed_handlers, town_scene_slot_45_animation_tables, town_scene_slot_45_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
