#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/person/object.h"


/* Loads the animations, clears the motion ID and starts run_record_countdown_follow_up with a 5-tick countdown. */
void initialize_countdown_follow_up_entry_group(TownObjectRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    set_direction_animations(object, sprite, countdown_follow_up_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = run_record_countdown_follow_up;
    object->timer = 5;
}
