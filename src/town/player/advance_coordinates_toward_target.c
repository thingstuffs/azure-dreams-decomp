#include "town/player/position_handlers.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player.h"
#include "town/player/object.h"

/* Advance the fixed-point coordinates toward their targets and finish when the countdown expires. */
void update_raised_player_move_to_target(TownPlayerRecord *player, ObjectPosition *position) {
    s32 remaining;
    s32 current_y;
    s32 current_x;
    s16 steps_left;
    s32 target_y;

    steps_left = --player->timer;
    if (steps_left > 0) {
        current_x = position->x.v;
        position->x.v = current_x + (((player->target_x_or_item_subtype << 16) - current_x) / steps_left);
        target_y = player->target_y_or_item_kind;
        current_y = position->y.v;
        remaining = player->timer;
        position->y.v = current_y + (((target_y << 16) - current_y) / remaining);
        return;
    }
    position->x.v = player->target_x_or_item_subtype << 16;
    position->y.v = player->target_y_or_item_kind << 16;
    clear_object_velocity((position));
    player->sub_callback = &update_falling_actor_and_handle_ground;
}
