#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "slus/map_state.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/* Counts Mia's tailing up to 5 and returns 0; returns 1 once it has ended, or at 5 when coming from map 7. */
s32 advance_mia_bikou_counter(SceneObjectSet *set, s32 entry_index) {
    s32 count;
    s32 next_count;
    s32 capped_count;

    if (get_script_flag_mask(Ft_s07_mia_bikou_end) != 0) {
        set_indexed_choice_flag(set, entry_index);
        return 1;
    }

    count = read_script_flag_range(Ftt_pad83, 3);
    if (town_scene_root->links->map_state->previous_map_index == 7 && count >= 5) {
        return 1;
    }

    next_count = count + 1;
    capped_count = 5;
    if (next_count < 6) {
        capped_count = next_count;
    }
    write_script_flag_range(Ftt_pad83, capped_count, 3);
    func_8001DCD4(town_scene_root->links->map_state->previous_map_index);
    return 0;
}
