/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"

extern s32 D_80090C68;

/* Selects reset_countdown_direction_frames and installs D_80090C68 with action count 0x15. */
void init_flagged_entity_action(TownPlayerRecord *record, struct ObjectPosition *unused, struct SpriteFrameState *handler_context) {
    dispatch_selected_entry_if_nonzero(reset_countdown_direction_frames, record, handler_context);
    record->action_callback = &D_80090C68;
    record->timer = 0x15;
}
