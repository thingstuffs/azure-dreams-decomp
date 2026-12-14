#include "town/scene/record_actions.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Run the follow-up handlers when func_800176B8 returns a nonzero result. */
s32 apply_entry_values_and_set_nico_love(struct TownObjectSet *record, s32 entry_index) {
    s32 handler_result;

    handler_result = func_800176B8(record, entry_index);
    if (handler_result != 0) {
        set_script_flag_bit(Ft_niko_love);
        write_script_flag_range(F_sbs34_pad16, 3, 2);
    }
    return handler_result;
}
