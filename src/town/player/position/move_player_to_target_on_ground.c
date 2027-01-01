#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "town/player/record.h"
#include "common.h"
#include "town/person/position.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"

/* Move the player to the target X and Y over the remaining updates, following the ground height, and return to
 * standing on arrival. */
void move_player_to_target_on_ground(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 steps_left;
    s32 remaining;

    steps_left = --player->timer;
    remaining = steps_left;
    if (remaining <= 0) {
        position->x.v = player->target_x_or_item_subtype << 16;
        position->y.v = player->target_y_or_item_kind << 16;
        stand_player_and_schedule_mode_dispatch(player, position, sprite);
    } else {
        s32 x;
        s32 y;

        x = position->x.v;
        position->x.v = x +
                        ((player->target_x_or_item_subtype << 16) - x) / remaining;
        y = position->y.v;
        position->y.v = y +
                        ((player->target_y_or_item_kind << 16) - y) / player->timer;
    }
    position->z.w.i = query_ground_height(position);
}
