#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/set_direction_animations.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/person/position_callbacks_api.h"
#include "town/person/object.h"

/* Loads the animations, clears the motion ID and moves the person toward the offset town position for 300 ticks. */
void init_offset_town_position_entry_group(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                           SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, offset_town_position_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = move_toward_offset_town_position;
    object->timer = 300;
}
