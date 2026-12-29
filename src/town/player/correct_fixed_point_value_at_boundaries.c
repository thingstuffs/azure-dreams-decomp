#include "common.h"
#include "shared/entity.h"
#include "town/player/position.h"
#include "town/player.h"
#include "town/player/position_handlers.h"

#include "town/player/probe_offset_data.h"

/* Keeps the town player's Y inside the collision limits: a positive town_secondary_probe_offset tests only the upper
 * limit, a negative one only the lower, zero both. */
void clamp_y_to_probe_bounds(ObjectPosition *position) {
    s32 upper_bound;
    s32 neutral_upper_bound;
    s32 lower_bound;

    if (town_secondary_probe_offset > 0) {
        upper_bound = get_probe_min_y_result(position) << 0x10;
        if (position->y.v >= upper_bound) {
            set_player_y_and_sync_collision((position), upper_bound);
            return;
        }
    } else {
        if (town_secondary_probe_offset >= 0) {
            neutral_upper_bound = get_probe_min_y_result(position) << 0x10;
            if (position->y.v >= neutral_upper_bound) {
                set_player_y_and_sync_collision((position), neutral_upper_bound);
            }
        }
        lower_bound = (query_larger_position_result(position) << 0x10) - 1;
        if (lower_bound >= position->y.v) {
            set_player_y_to_lower_bound_and_sync_collision(position, lower_bound);
        }
    }
}
