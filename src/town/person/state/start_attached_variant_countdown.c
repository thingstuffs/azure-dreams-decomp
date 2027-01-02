#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/state.h"
#include "town/person/object.h"

/* Starts a 6-tick action: loads its animations, clears the motion ID and keeps motion_param as the variant of the
 * object it then creates. */
void start_attached_variant_countdown(TownObjectRecord *entity, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    set_direction_animations(entity, sprite, entity_action_state_heading_entries);
    (object_index_slots[entity->slot].motion_id) = 0;
    entity->handler = spawn_attached_variant_on_timeout;
    entity->timer = 6;
    entity->variant = object_index_slots[entity->slot].motion_param;
}
