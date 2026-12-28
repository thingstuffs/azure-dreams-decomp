/* The player's bicycle ride frames and the routines that put the player on the bicycle. */
#include "town/player/effect_handlers_g00576.h"
#include "town/player/record.h"
#include "town/player.h"
#include "town/player/effect.h"

/* Put the player on the bicycle: set its update, riding frames and town movement action, and remove the registered
 * drawing. */
void install_player_bicycle_handlers(TownPlayerRecord *record_data, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    NODE_HEADER(record_data)->update_callback = update_player_on_bicycle;
    store_entry_and_set_frame(bicycle_ride_direction_frames, record_data, sprite);
    record_data->action_callback = &update_town_movement_and_actions;
    overlay_height_in_range = 0;
    unlink_node_if_registered(record_data);
}

/* Update the target using two values from the preceding state block. */
void start_player_bicycle_ride(void) {
    TownPlayerRecord *target = &town_player_record;
    ObjectNodeHeader *node = NODE_HEADER(target);


    install_player_bicycle_handlers(target, node->position, node->sprite);
}
