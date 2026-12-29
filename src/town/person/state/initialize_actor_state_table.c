#include "common.h"
#include "town/person/state.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "town/person/action_heading_tables.h"
#include "town/data.h"

/* Start the one-shot direction animation and schedule a reset when it finishes. */
void start_one_shot_person_animation(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, person_state_table_init_entries);
    schedule_person_reset_after_animation(actor, position, sprite);
}
