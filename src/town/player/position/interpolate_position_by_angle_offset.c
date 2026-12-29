#include "common.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "town/player/object.h"
#include "town/player/position.h"

/* Interpolate the position toward an angle-based offset until the countdown expires. */
void interpolate_position_by_angle_offset(TownPlayerRecord *player, ObjectPosition *position) {
    s32 old_y;

    player->timer--;
    if (player->timer > 0) {
        position->x.v =
            ((rsin(player->facing) << 9)
             + (player->move_target_x << 0x10)
             + position->x.v) / 2;
        position->y.v =
            ((rcos(player->facing) << 9)
             + (player->move_target_y << 0x10)
             + (old_y = position->y.v)) / 2;
        return;
    }
    clear_object_velocity(position);
    player->timer = 7;
    player->sub_callback = move_position_toward_target_and_finish;
}
