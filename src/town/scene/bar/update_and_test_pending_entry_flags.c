#include "town/scene/flags.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/record_actions.h"
#include "town/player/state.h"
#include "town/scene/flags/event_checks.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

/* Return 1, clearing F_sbs32_pad25, if that flag is set and the entry check passes; else reserve town stream 15 and
 * return 0. */
s32 update_and_test_pending_entry_flags(SceneObjectSet *set, s32 entry_index) {
    TownResourceContext *root;

    set_script_flag_sbs32_pad34();
    if (get_script_flag_mask(F_sbs32_pad25) != 0) {
        set_current_entry_script_flag();
        if (apply_choice_flag_if_unblocked(set, entry_index) != 0) {
            clear_script_flag_bit(F_sbs32_pad25);
            return 1;
        }
    }

    root = town_scene_root;
    root->services->town_seq_reserve(TOWN_STREAM_BAR_ALTERNATE, AUDIO_PLAY_SEQUENCE);
    return 0;
}
