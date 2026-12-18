/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/position_handlers.h"


/* Selects type_three_action_handler_table and installs D_80091F64 with action count 3. */
void initialize_action_object_type_three(TownPlayerRecord *record, void *ptr, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(type_three_action_handler_table, record, sprite);
    record->action_callback = &D_80091F64;
    record->timer = 3;
}
