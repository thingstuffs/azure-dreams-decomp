#include "town/scene/list_setup.h"
#include "common.h"
#include "town/person/object/set_direction_animations.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"
#include "town/system.h"
#include "town/person/object.h"

/* Loads countdown_handler_heading_entries, clears the motion ID and installs install_handler_on_timer_expiry with a
 * count of 13.
 */
void init_countdown_handler_entry_group(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                        struct SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, countdown_handler_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = install_handler_on_timer_expiry;
    object->timer = 13;
}
