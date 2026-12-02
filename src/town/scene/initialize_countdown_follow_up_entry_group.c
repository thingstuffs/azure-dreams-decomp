#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"

extern void run_record_countdown_follow_up(void *, s32, s32);

/*
 * Initializes entries from countdown_follow_up_heading_entries, clears the indexed object slot, and installs
 * run_record_countdown_follow_up with count 5.
 */
void initialize_countdown_follow_up_entry_group(TownObjectRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *output)
{
    initialize_object_entries(object, output, countdown_follow_up_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = run_record_countdown_follow_up;
    object->timer = 5;
}
