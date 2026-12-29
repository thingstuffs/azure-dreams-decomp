#include "common.h"
#include "town/person.h"
#include "town/person/state.h"
#include "shared/object_index_slots.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "shared/town_person_ids.h"

/* mascot_anime_chg: set the mascot's handler to entry value_index + 1 of town_slot_2_state_handlers. */
void mascot_anime_chg(s32 value_index) {
    TownObjectRecord *mascot = NODE_BODY(object_index_slots[TOWN_PERSON_KEWNE].node);

    mascot->handler = town_slot_2_state_handlers[value_index + 1];
}
