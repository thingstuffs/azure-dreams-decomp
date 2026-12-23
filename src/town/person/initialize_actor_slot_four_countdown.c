#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/data.h"
#include "town/person/mother_event_motion_g00670.h"

void initialize_actor_slot_four_countdown(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(actor, sprite, mother_event_object_entries);
    mother_event_reset_byte = 0;
    actor->handler = move_mother_event_output_to_target;
    actor->timer = 16;
}
