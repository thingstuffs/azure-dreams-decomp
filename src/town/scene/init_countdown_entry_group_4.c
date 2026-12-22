#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/system.h"
#include "town/person/object.h"


/*
 * Initializes entries from D_800D77B8, clears the indexed object slot, and installs run_setup_on_timer_expiry
 * with count 4.
 */
void init_countdown_entry_group_4(TownObjectRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    initialize_object_entries(object, sprite, scene_group_4_initial_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = run_setup_on_timer_expiry;
    object->timer = 4;
}
