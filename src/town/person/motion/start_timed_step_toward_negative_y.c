#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"

#include "shared/object_index_slots.h"

/* Loads animation set 6, clears the motion ID and starts step_person_y_down, a 32-tick walk toward smaller Y.
 * Three further places of this source start the walks in the other three directions. */
void start_timed_step_toward_negative_y(TownObjectRecord *actor, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite) {
    TownAnimationSource *entries = actor->descriptor->entries[6];

    set_direction_animations(actor, sprite, entries);
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = step_person_y_down;
    actor->timer = 32;
}
