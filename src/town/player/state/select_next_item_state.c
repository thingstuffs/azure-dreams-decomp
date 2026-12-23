#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/map/resource.h"
#include "town/map/town_map_calls.h"
#include "town/player/state.h"

#include "town/player/action_initializers.h"
#include "town/player.h"
#include "town/shop/item.h"
#include "town/player/item.h"

/* Select the object's next state based on slot availability. */
void select_next_item_state(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    if (get_item_chk() == -1) {
        write_resource_command(town_item_menu_bag_full_message, 0x11);
        set_deferred_dispatch_handler(player, position, sprite);
        town_player_action_callback = initialize_scene_action_record;
        return;
    }
    init_timed_dispatch_action(player, position, sprite);
    town_interaction_pending = 0;
}
