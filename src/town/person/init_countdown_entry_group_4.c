#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/set_direction_animations.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/system.h"
#include "town/person/object.h"

/* Loads the group 4 animations, clears the motion ID and applies the person's normal setup after 4 ticks. */
void init_countdown_entry_group_4(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                  struct SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, scene_group_4_initial_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = run_setup_on_timer_expiry;
    object->timer = 4;
}
