#include "town/player/position_handlers.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"


#include "town/player/object/entity_record_fields.h"
#include "town/player.h"
#include "town/player/object.h"

/* Advance the fixed-point coordinates toward their targets and finish when the countdown expires. */
void advance_coordinates_toward_target(TownPlayerRecord *player, ObjectPosition *position) {
    s32 remaining;
    s32 current_y;
    s32 current_x;
    u16 steps_left;
    s32 target_y;

    steps_left = --player->timer;
    if ((s16) steps_left > 0) {
        current_x = position->x.v;
        position->x.v = (s32) (current_x + ((s32) ((player->target_x << 0x10)
            - current_x) / (s16) steps_left));
        target_y = player->target_y;
        current_y = position->y.v;
        remaining = player->timer;
        position->y.v = (s32) (current_y + ((s32) ((target_y << 0x10) - current_y) / remaining));
        return;
    }
    position->x.v = (s32) (player->target_x << 0x10);
    position->y.v = (s32) (player->target_y << 0x10);
    clear_object_velocity((position));
    player->sub_callback = &update_falling_actor_and_handle_ground;
}
