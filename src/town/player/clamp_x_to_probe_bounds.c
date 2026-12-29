#include "common.h"
#include "shared/entity.h"

#include "town/player/probe_offset_data.h"
#include "town/player/position_handlers.h"

/* Keeps the town player's X inside the collision limits: a positive town_primary_probe_offset tests only the upper
 * limit, a negative one only the lower, zero both. */
#include "town/player.h"

void clamp_x_to_probe_bounds(ObjectPosition *position) {
    s32 upper_bound;
    s32 neutral_upper_bound;
    s32 lower_bound;

    if (town_primary_probe_offset > 0) {
        upper_bound = get_probe_min_result(position) << 0x10;
        if (position->x.v >= upper_bound) {
            set_player_x_and_sync_collision((position), upper_bound);
            return;
        }
    } else {
        if (town_primary_probe_offset >= 0) {
            neutral_upper_bound = get_probe_min_result(position) << 0x10;
            if (position->x.v >= neutral_upper_bound) {
                set_player_x_and_sync_collision((position), neutral_upper_bound);
            }
        }
        lower_bound = (get_probe_max_result(position) << 0x10) - 1;
        if (lower_bound >= position->x.v) {
            set_player_x_to_lower_bound_and_sync_collision(position, lower_bound);
        }
    }
}
