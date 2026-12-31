#include "town/scene/flags.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/record_actions.h"
#include "town/player/state.h"
#include "town/scene/event.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

/* Set F_sbs32_pad33. Return 1, clearing F_sbs32_pad25, if that flag, which carrying the Blue Cape clears first, and
 * the entry check pass; else reserve town stream 14. */
s32 advance_okami_cape_event_flags(SceneObjectSet *set, s32 entry_index) {
    set_script_flag_sbs32_pad34();
    init_okami_give_cape_state();
    set_script_flag_bit(F_sbs32_pad33);
    if (get_script_flag_mask(F_sbs32_pad25) == 0) {
        town_scene_root->services->town_seq_reserve(TOWN_STREAM_BAR, AUDIO_PLAY_SEQUENCE);
        return 0;
    }
    set_current_entry_script_flag();
    if (apply_choice_flag_if_unblocked(set, entry_index) == 0) {
        town_scene_root->services->town_seq_reserve(TOWN_STREAM_BAR, AUDIO_PLAY_SEQUENCE);
        return 0;
    }
    clear_script_flag_bit(F_sbs32_pad25);
    return 1;
}
