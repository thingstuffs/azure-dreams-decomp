/* Select descriptor entry 4, clear the motion ID and restore normal setup after 21 ticks. */
#include "common.h"
#include "town/system/object_hooks.h"
#include "shared/object_index_slots.h"

#include "town/person/object/object_entries_aliases.h"
#include "town/person/object.h"
#include "town/system.h"

void restart_person_countdown_update(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                     SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[4]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = run_setup_on_timer_expiry;
    object->timer = 21;
}
