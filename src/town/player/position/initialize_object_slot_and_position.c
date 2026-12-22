#include "town/player/indexed_action_entries.h"
#include "common.h"
#include "town/player.h"
#include "shared/object_index_slots.h"
#include "shared/town_handler.h"
#include "town/menu.h"


/* Initialize the town object, clear its slot flags, and apply its coordinates. */
void initialize_object_slot_and_position(TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(slot_position_action_direction_frames, player, sprite);
    object_index_slots[1].motion_id = 0;
    player->sub_callback = forward_state_callback_dispatch;
    object_index_slots[1].active = 0;
    create_item_category_effect(player->target_x, player->target_y);
}
