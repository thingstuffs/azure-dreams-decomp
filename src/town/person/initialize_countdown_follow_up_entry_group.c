#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/set_direction_animations.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Loads the animations, clears the motion ID and starts reset_fur_animations_after_countdown with a 5-tick countdown. */
void init_countdown_follow_up_entry_group(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                          struct SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, countdown_follow_up_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = reset_fur_animations_after_countdown;
    object->timer = 5;
}
