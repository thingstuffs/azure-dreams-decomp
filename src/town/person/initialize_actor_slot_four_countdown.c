#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/data.h"
#include "town/person/mother/mother_event_motion.h"

/* Loads Mother's event animations and starts a move of 16 ticks, move_mother_event_output_to_target. The further places
 * of this source start moves of other persons. */
void start_timed_mother_event_move_to_anchor(TownObjectRecord *actor, ObjectPosition *unused_position,
                                             SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, mother_event_object_entries);
    mother_event_reset_byte = 0;
    actor->handler = move_mother_event_output_to_target;
    actor->timer = 16;
}
