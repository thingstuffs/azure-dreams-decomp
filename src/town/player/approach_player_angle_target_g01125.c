/* Approach player angle target. */
#include "town/player/approach_player_angle_target_g01125.h"
#include "town/player.h"

/* Move toward an angle-offset target and advance state when the timer expires. */
void approach_player_angle_target(TownPlayerRecord *player, ObjectPosition *position) {
    s16 target_x;
    s16 target_z;
    s16 frames_left;

    target_x = player->target_x - (rsin(player->facing - 0x80) / 48);
    target_z = player->target_y - (rcos(player->facing - 0x80) / 48);
    frames_left = --player->timer;
    position->x.w.i = approach_scalar_target(frames_left, position->x.w.i, target_x);
    position->y.w.i = approach_scalar_target(player->timer, position->y.w.i, target_z);
    if (player->timer <= 0) {
        player->timer = 0x10;
        player->sub_callback = &update_player_countdown_values;
    }
}

/* Updates two values using a countdown and switches state when it expires. */
void update_player_countdown_values(TownPlayerRecord *player, ObjectPosition *position) {
    u16 ticks_left;

    ticks_left = --player->timer;
    position->x.w.i = approach_scalar_target((s16) ticks_left, position->x.w.i, player->target_x);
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
        u32 current_shifted = (u32)current << 16;
        return (s16)(current + (((s32)target - ((s32)current_shifted >> 16)) / divisor));
    }
    return current;
}
