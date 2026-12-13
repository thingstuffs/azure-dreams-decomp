#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/person/motion_callbacks_api.h"
#include "town/person/object.h"



/*
 * Initializes offset_target_motion_heading_entries, clears the indexed object slot and installs
 * move_toward_offset_target with count 120.
 */
void initialize_offset_target_entry_group(TownObjectRecord *object, struct ObjectPosition *unused_position, SpriteFrameState *output)
{
    initialize_object_entries(object, output, offset_target_motion_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = move_toward_offset_target;
    object->timer = 120;
}
