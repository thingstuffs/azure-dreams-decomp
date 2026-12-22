#include "town/player/motion.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"

#include "town/player/initialize_record_with_handler_table_api.h"
#include "town/person/position.h"
#include "town.h"
#include "shared/sprite_frame_state.h"

/* Refreshes height and steps negative X until the countdown becomes negative, then resets the handler. */
void step_actor_minus_x_for_timer(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 ticks_left;

    position->z.w.i = query_lowered_transform_position(position);
    ticks_left = ((u16)player->timer) - 1;
    player->timer = ticks_left;
    if ((s16) ticks_left < 0) {
        initialize_record_with_handler_table(player, (position), sprite);
        return;
    }
    position->x.v += -0x20000;
}
