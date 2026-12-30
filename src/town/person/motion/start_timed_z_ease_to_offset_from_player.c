#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person.h"
#include "town/person/motion.h"

/* Clear the motion ID and start a 16-tick approach that first brings the person's height halfway to a height near the
 * player's each tick. */
void start_timed_z_ease_to_offset_from_player(TownObjectRecord *actor, ObjectPosition *unused_position,
                                              SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, halfway_motion_heading_entries);
    object_index_slots[actor->slot].motion_id = 0;
    actor->timer = 16;
    actor->handler = move_person_z_halfway_to_offset_from_player;
}
