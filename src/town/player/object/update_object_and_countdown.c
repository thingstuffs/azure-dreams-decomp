#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/player/object.h"

#include "town/player/initialize_record_with_handler_table_api.h"
#include "town/person/position.h"


/* Move the player 2 units toward smaller Y each update, following the height, until the timer runs out, then returns
 * to standing. */
void step_actor_minus_y_for_timer(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 ticks_left;

    position->z.w.i = query_ground_height(position);
    ticks_left = player->timer - 1;
    player->timer = ticks_left;
    if (ticks_left < 0) {
        stand_player_and_schedule_mode_dispatch(player, (position), sprite);
        return;
    }
    position->y.v += WORLD_UNITS(-2);
}
