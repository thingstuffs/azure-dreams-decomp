#include "common.h"
#include "shared/object_node.h"
#include "town/player.h"
#include "shared/town_handler.h"
#include "engine/node.h"
#include "town/map/object.h"
#include "town/map/motion.h"
#include "town/data.h"
#include "shared/direction.h"



/* Sets up the player for the minigame: its motion handler, facing and direction frames, and callbacks hooked into two
 * sets of flagged sprite commands. */
void init_minigame_player_actor(TownPlayerRecord *object_data, struct ObjectPosition *unused_position, SpriteFrameState *sprite) {
    NODE_HEADER(object_data)->update_callback = &update_player_minigame_motion;
    object_data->facing_sector = -1;
    object_data->facing = 3 * ANGLE_QUARTER_TURN;
    object_data->display_facing = 3 * ANGLE_QUARTER_TURN;
    sprite->scale_x = sprite->scale_y = ONE;
    sprite->color.word = COLOR_NEUTRAL;
    sprite->frameTable = minigame_player_direction_frames;
    store_entry_and_set_frame(minigame_player_direction_frames, object_data, sprite);
    unlink_node_if_registered(object_data);
    set_town_sprite_group_callback(0x24, store_pending_value_and_get_source);
    set_player_sprite_group_callback(0xE4, take_pending_sprite_command);
}
