#include "common.h"
#include "town/person/state.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "town/person/action_heading_tables.h"
#include "town/data.h"

/* Initialize the actor with the state table and run its follow-up handler. */
void initialize_actor_state_table(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    initialize_object_entries(actor, sprite, person_state_table_init_entries);
    clear_record_indexed_flag(actor, position, sprite);
}
