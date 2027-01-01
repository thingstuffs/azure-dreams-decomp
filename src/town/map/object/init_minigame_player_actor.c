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
void init_minigame_player_actor(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                SpriteFrameState *sprite) {
    NODE_HEADER(player)->update_callback = &update_player_minigame_motion;
    player->facing_sector = TOWN_SECTOR_UNSET;
    player->facing = 3 * ANGLE_QUARTER_TURN;
    player->display_facing = 3 * ANGLE_QUARTER_TURN;
    sprite->scale_x = sprite->scale_y = ONE;
    sprite->color.word = COLOR_NEUTRAL;
    sprite->frameTable = minigame_player_direction_frames;
    store_entry_and_set_frame(minigame_player_direction_frames, player, sprite);
    unlink_node_if_registered(player);
    set_town_sprite_group_callback(0x24, save_sprite_command_and_jump_to_reference_sprite);
    set_player_sprite_group_callback(TOWN_ANIM_GROUP_COURSE, take_pending_sprite_command);
}
