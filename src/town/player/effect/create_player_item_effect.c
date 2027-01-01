#include "town/player/indexed_action_entries.h"
#include "common.h"
#include "town/player.h"
#include "shared/object_index_slots.h"
#include "shared/town_handler.h"
#include "town/menu.h"
#include "shared/town_person_ids.h"

/* Shows the action frames, clears slot 1's motion ID and active flag, restores state dispatch and creates the item's
 * sprite. */
void create_player_item_effect(TownPlayerRecord *player, struct ObjectPosition *position,
                               struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(slot_position_action_direction_frames, player, sprite);
    object_index_slots[TOWN_PERSON_PLAYER].motion_id = 0;
    player->sub_callback = forward_state_callback_dispatch;
    object_index_slots[TOWN_PERSON_PLAYER].active = 0;
    create_item_category_effect(player->target_x_or_item_subtype, player->target_y_or_item_kind);
}
