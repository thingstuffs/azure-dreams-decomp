#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/player/motion.h"

#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "town/person/position.h"
#include "shared/sprite_frame_state.h"

/* Approach the saved X and Y over the remaining ticks, then snap there, restore facing and stand. */
void move_player_toward_target_with_timer(TownPlayerRecord *player, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    s16 steps_left;

    position->z.w.i = query_ground_height(position);
    steps_left = player->timer - 1;
    player->timer = steps_left;
    if (steps_left <= 0) {
        position->x.w.i = player->move_target_x;
        position->y.w.i = player->move_target_y;
        player->facing = player->saved_facing;
        stand_player_and_schedule_mode_dispatch(player, (position), sprite);
        return;
    }
    position->x.w.i += (player->move_target_x - position->x.w.i) / steps_left;
    position->y.w.i += (player->move_target_y - position->y.w.i) / player->timer;
}
