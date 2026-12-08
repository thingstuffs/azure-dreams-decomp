/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/object.h"


/* Selects action_object_handler_table and installs update_airborne_object_with_land_effects. */
void initialize_action_object(TownPlayerRecord *record, struct ObjectPosition *ptr, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(action_object_handler_table, record, sprite);
    record->action_callback = &update_airborne_object_with_land_effects;
}
