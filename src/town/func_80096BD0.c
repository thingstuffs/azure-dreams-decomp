/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player.h"

extern s32 D_800D00C0[];

/* Selects the slot-six direction frames and installs update_countdown_and_fallback with count six. */
void initialize_action_object_type_six(TownPlayerRecord *record, void *ptr, void *ptr2) {
    dispatch_selected_entry_if_nonzero(D_800D00C0, record, ptr2);
    record->action_callback = &update_countdown_and_fallback;
    record->timer = 6;
}
