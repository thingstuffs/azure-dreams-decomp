#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/object.h"


/* Selects reset_countdown_direction_frames and installs update_entity_and_handle_flagged_action with action count 0x15. */
void init_flagged_entity_action(TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(reset_countdown_direction_frames, player, sprite);
    player->action_callback = &update_entity_and_handle_flagged_action;
    player->timer = 0x15;
}
