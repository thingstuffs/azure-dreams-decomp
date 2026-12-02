#include "common.h"
#include "town/player/state_update_g00548.h"
#include "shared/town_handler.h"
#include "town/player.h"

extern s32 scene_fallback_request_address;

/* Initialize the record and set its first pointer to D_80093638. */
void initialize_scene_record(TownPlayerRecord *record, void *ptr, void *ptr2) {
    dispatch_selected_entry_if_nonzero(town_scene_record_handlers, record, ptr2);
    record->action_callback = &scene_fallback_request_address;
}
