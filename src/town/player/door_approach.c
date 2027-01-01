/* Walk the player to a target in timed steps, optionally approaching a point beside it first. */
#include "town/player/door_approach.h"
#include "town/player.h"

/* Walks the player to a point beside the target, offset by the facing; then gives 16 ticks for the target itself. */
void walk_player_to_offset_point(TownPlayerRecord *player, ObjectPosition *position) {
    s16 target_x;
    s16 target_y;
    s16 frames_left;

    target_x = player->target_x_or_item_subtype - (rsin(player->facing - 0x80) / 48);
    target_y = player->target_y_or_item_kind - (rcos(player->facing - 0x80) / 48);
    frames_left = --player->timer;
    position->x.w.i = approach_scalar_target(frames_left, position->x.w.i, target_x);
    position->y.w.i = approach_scalar_target(player->timer, position->y.w.i, target_y);
    if (player->timer <= 0) {
        player->timer = 16;
        player->sub_callback = &walk_player_to_target_point;
    }
}

/* Moves the player toward the target X and Y as the timer runs out, then sets noop_door_approach with a timer of 32. */
void walk_player_to_target_point(TownPlayerRecord *player, ObjectPosition *position) {
    s16 ticks_left;

    ticks_left = --player->timer;
    position->x.w.i = approach_scalar_target(ticks_left, position->x.w.i, player->target_x_or_item_subtype);
    position->y.w.i = approach_scalar_target(player->timer, position->y.w.i, player->target_y_or_item_kind);
    if (player->timer <= 0) {
        player->timer = 32;
        player->sub_callback = &noop_door_approach;
    }
}

/* Performs no operation. */
void noop_door_approach(void) {
}

/* Add the target gap divided by the divisor to the current value. Return it unchanged for a zero divisor. */
s16 approach_scalar_target(s32 divisor, s16 current, s16 target) {
    if (divisor != 0) {
        return current + (target - current) / divisor;
    }
    return current;
}
