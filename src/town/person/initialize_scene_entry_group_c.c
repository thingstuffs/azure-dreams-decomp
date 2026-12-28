#include "dungeon/actor/object.h"
#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Loads the group 8 animations, clears the motion ID and starts the next handler with an 8-tick timer. */
void initialize_scene_entry_group_8(struct TownObjectRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    set_direction_animations(object, sprite, scene_group_8_initial_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = func_800C899C;
    object->timer = 8;
}
