#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "town/player.h"

   /* Initialize the record with its handler, count, and a value from the source record. */
void initialize_source_bound_action(TownPlayerRecord *record, UnsignedCountdownView *source_record, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(ground_action_direction_frames, record, sprite);
    record->action_callback = &update_ground_timed_action;
    record->timer = 5;
    record->move_target_z = (u16) source_record->unk_0A;
}
