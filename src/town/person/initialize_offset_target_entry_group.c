#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/set_direction_animations.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/person/motion_callbacks_api.h"
#include "town/person/object.h"

/* Loads the animations, clears the motion ID and moves the person toward the offset target for 120 ticks. */
void init_offset_target_entry_group(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, offset_target_motion_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = move_toward_offset_target;
    object->timer = 120;
}
