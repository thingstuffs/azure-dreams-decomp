#include "common.h"
#include "shared/entity.h"
#include "m2c_compat.h"
#include "town/player/position.h"
#include "town/player.h"
#include "town/player/position_handlers.h"

void set_global_800_cfcec_initialize_call_callee_800954_dc(ObjectPosition *, s32);                  /* extern */
#include "town/player/probe_offset_data.h"

/* Applies fixed-point boundary corrections according to town_secondary_probe_offset. */
void correct_fixed_point_value_at_boundaries(ObjectPosition *position) {
    s32 upper_bound;
    s32 neutral_upper_bound;
    s32 lower_bound;

    if (town_secondary_probe_offset > 0) {
        upper_bound = query_lower_bound_with_x_offset(position) << 0x10;
        if (position->y.v >= upper_bound) {
            set_player_y_and_sync_collision((position), upper_bound);
            return;
        }
    } else {
        if (town_secondary_probe_offset >= 0) {
            neutral_upper_bound = query_lower_bound_with_x_offset(position) << 0x10;
            if (position->y.v >= neutral_upper_bound) {
                set_player_y_and_sync_collision((position), neutral_upper_bound);
            }
        }
        lower_bound = (query_larger_position_result(position) << 0x10) - 1;
        if (lower_bound >= position->y.v) {
            set_global_800_cfcec_initialize_call_callee_800954_dc(position, lower_bound);
        }
    }
}
