#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/person/position_callbacks_api.h"
#include "town/person/object.h"



/*
 * Initializes offset_town_position_heading_entries, clears the indexed object slot and installs
 * move_toward_offset_town_position with count 300.
 */
void initialize_offset_town_position_entry_group(TownObjectRecord *object, struct ObjectPosition *unused_position, SpriteFrameState *output)
{
    initialize_object_entries(object, output, offset_town_position_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = move_toward_offset_town_position;
    object->timer = 300;
}
