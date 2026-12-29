/* Walk the player toward a point offset by the facing angle, then allow 16 ticks to approach the target X and Y. */
#include "town/player/approach_player_angle_target_g01125.h"
#include "town/player.h"

/* Walks the player to a point beside the target, offset by the facing; then gives 16 ticks for the target itself. */
void walk_player_to_offset_point(TownPlayerRecord *player, ObjectPosition *position) {
    s16 target_x;
    s16 target_y;
    s16 frames_left;

    target_x = player->target_x - (rsin(player->facing - 0x80) / 48);
    target_y = player->target_y - (rcos(player->facing - 0x80) / 48);
    frames_left = --player->timer;
    position->x.w.i = approach_scalar_target(frames_left, position->x.w.i, target_x);
    position->y.w.i = approach_scalar_target(player->timer, position->y.w.i, target_y);
    if (player->timer <= 0) {
        player->timer = 0x10;
        player->sub_callback = &walk_player_to_target_point;
    }
}

/* Moves the player toward the target X and Y as the timer runs out, then sets player_no_op with a timer of 32. */
void walk_player_to_target_point(TownPlayerRecord *player, ObjectPosition *position) {
    s16 ticks_left;

    ticks_left = --player->timer;
    position->x.w.i = approach_scalar_target(ticks_left, position->x.w.i, player->target_x);
    position->y.w.i = approach_scalar_target(player->timer, position->y.w.i, player->target_y);
    if (player->timer <= 0) {
        player->timer = 0x20;
        player->sub_callback = &player_no_op;
    }
}

/* Performs no operation. */
void player_no_op(void) {
}

/* Move the current value toward the target by the given divisor. */
s16 approach_scalar_target(s32 divisor, s16 current, s16 target)
{
    if (divisor != 0) {
        u32 current_shifted = current << 16;
        return current + ((target - ((s32)current_shifted >> 16)) / divisor);
    }
    return current;
}
