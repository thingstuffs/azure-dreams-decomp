#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/item.h"
#include "town/player/position.h"

/* Initialize an object with its handler, two settings, and a state value of 20. */
void initialize_returned_item_action(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    u16 secondSetting;

    dispatch_selected_entry_if_nonzero(expiring_movement_direction_frames, player, sprite);
    player->move_target_x = position->x.w.i;
    secondSetting = position->y.w.i;
    player->action_callback = approach_linked_position_until_timeout;
    player->timer = 0x14;
    player->move_target_y = secondSetting;
}
