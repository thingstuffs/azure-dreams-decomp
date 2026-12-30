#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_handler.h"
#include "town/player/motion.h"
#include "town/player/object.h"
#include "town/player/position.h"

#include "shared/object_node.h"

/* Saves the player's X and Y as movement target, stops the player and runs interpolate_position_by_angle_offset with
 * a timer of 8. */
void start_player_step_out_and_back(TownPlayerRecord *player, ObjectPosition *position,
                                    struct SpriteFrameState *sprite) {
    unsigned short move_target_y;

    dispatch_selected_entry_if_nonzero(motion_interpolation_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->move_target_x =
        position->x.w.i;
    move_target_y = position->y.w.i;
    player->timer = 8;
    player->sub_callback = interpolate_position_by_angle_offset;
    player->move_target_y = move_target_y;
    clear_object_velocity(position);
}
