#include "common.h"
#include "town/person/state_updates.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object.h"
#include "town/data.h"

/* Give the person the handlers, animations and descriptor of Cherrl and Chappie; its normal setup is applied when the first
 * animation ends. */
void initialize_object_tables(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    object_index_slots[object->slot].motion_id = 0;
    object->state_handlers = cherrl_chappie_state_handlers;
    object->indexed_handlers = cherrl_chappie_indexed_handlers;
    object->animation_tables.lists = cherrl_chappie_animation_tables;
    object->descriptor = &cherrl_chappie_descriptor;
    set_direction_animations(object, sprite, cherrl_chappie_animation_entries);
    object->handler = dispatch_status_triggered_update;
}
