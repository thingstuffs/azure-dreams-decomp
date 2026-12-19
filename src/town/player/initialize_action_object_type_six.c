/* Recovered retail twin. */
#include "shared/town_handler_entries.h"
#include "common.h"
#include "town/player/record.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"


/* Selects the slot-six direction frames and installs update_countdown_and_fallback with count six. */
void initialize_action_object_type_six(TownPlayerRecord *record, ObjectPosition *ptr, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(D_800D00C0, record, sprite);
    record->action_callback = update_countdown_and_fallback;
    record->timer = 6;
}
