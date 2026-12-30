#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "common.h"
#include "town/player/object.h"
#include "town/player/position.h"

/* Move the position toward its target until the countdown expires, then finish the move. */
void move_position_toward_target_and_finish(TownPlayerRecord *player, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    s16 steps_left;
    s16 y_steps_left;

    steps_left = (player->timer -= 1);
    if (steps_left > 0) {
        position->x.v += ((player->move_target_x << 16) - position->x.v) / steps_left;
        position->y.v += ((player->move_target_y << 16) - position->y.v) / (y_steps_left = player->timer);
        return;
    }
    position->x.w.i = player->move_target_x;
    position->y.w.i = player->move_target_y;
    clear_object_velocity(position);
    stand_player_and_schedule_mode_dispatch(player, (position), sprite);
}
