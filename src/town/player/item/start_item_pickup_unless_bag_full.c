#include "common.h"
#include "engine/script/opcodes.h"
#include "town/shop/item_lookup.h"
#include "town/map/resource.h"
#include "town/map/town_map_calls.h"
#include "town/player/state.h"

#include "town/player/action_initializers.h"
#include "town/player.h"
#include "town/shop/item.h"
#include "town/player/item.h"

/* If the bag is full, show the message and defer standing. Otherwise start the pickup animation and clear the
 * pending interaction. */
void start_item_pickup_unless_bag_full(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    if (get_item_chk() == -1) {
        write_resource_command(town_item_menu_bag_full_message, SCRIPT_OP_WAIT_BUTTON);
        set_deferred_dispatch_handler(player, position, sprite);
        town_player_action_callback = start_player_standing;
        return;
    }
    start_player_pick_up_animation(player, position, sprite);
    town_interaction_pending = 0;
}
