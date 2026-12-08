/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/state.h"


void init_timed_dispatch_action(TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(counted_action_handler_table, record, sprite);
    record->action_callback = &update_entity_and_dispatch_timed_state;
    record->timer = 0xA;
}
