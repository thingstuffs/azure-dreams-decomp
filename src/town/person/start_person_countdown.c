#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "town/system/object_hooks.h"
#include "shared/town_object.h"

#include "shared/object_index_slots.h"
#include "town/person/action_heading_tables.h"
#include "town/system.h"



void start_person_countdown(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(actor, sprite, person_countdown_action_entries);
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = run_setup_on_timer_expiry;
    actor->timer = 28;
}
