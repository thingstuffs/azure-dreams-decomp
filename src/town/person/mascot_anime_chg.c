#include "common.h"
#include "town/person.h"
#include "town/person/state.h"
#include "shared/object_index_slots.h"
#include "shared/object_node.h"
#include "shared/town_object.h"

/* mascot_anime_chg: set the mascot animation from the indexed script value. */
void mascot_anime_chg(s32 value_index) {
    TownObjectRecord *mascot = NODE_BODY(object_index_slots[2].object);

    mascot->handler = town_slot_2_state_handlers[value_index + 1];
}
