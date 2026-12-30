#include "shared/town_handler.h"
#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "town/player.h"
#include "shared/entity.h"
#include "town/player/object.h"
#include "town/data.h"
#include "town/player/record.h"



/* Set Y velocity to close the adjusted gap over the remaining ticks. On expiry snap Y, stop, face a quarter turn
 * and select standing frames if available. Set the timer to 10 and switch to forward_player_state_update. */
#include "town/player_callbacks_api.h"
#include "shared/direction.h"

void advance_player_toward_target(TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite) {
    s32 target_index;
    s32 *target_y_offsets;
    s32 *target_y_offset;

    target_index = town_player_target_adjustment;
    target_y_offsets = player_target_y_offsets;
    target_y_offset = target_y_offsets + target_index;
    motion->velocity_y.v = (player->move_target_y * 0x10000 + *target_y_offset
        - motion->y.v) / player->timer;
    player->timer--;
    if ((player->timer * 0x10000) <= 0) {
        motion->y.v = player->move_target_y * 0x10000 + *target_y_offset;
        clear_object_velocity(motion);
        player->facing = ANGLE_QUARTER_TURN;
        player->timer = 0xA;
        dispatch_selected_entry_if_nonzero(standing_direction_frames, player, sprite);
        player->sub_callback = forward_player_state_update;
    }
}
