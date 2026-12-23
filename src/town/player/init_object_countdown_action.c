#include "town/player/turn_actions.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/object.h"




/*
 * Selects the linked handler table, clears the indexed object slot, and installs update_object_and_countdown with
 * count 0x20.
 */
void init_object_countdown_action(TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[6], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = update_object_and_countdown;
    player->timer = 0x20;
}
