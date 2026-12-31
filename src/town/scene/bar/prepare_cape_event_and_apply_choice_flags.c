#include "town/scene/flags.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/service.h"
#include "town/scene/event.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

/* Check for Okami's cape event and apply the choice. On success set F_sbs32_pad07 and return 1. Otherwise suppress
 * the sound effect, reserve stream 14 and return 0. */
s32 prepare_cape_event_and_apply_choice_flags(SceneObjectSet *set, s32 entry_index) {
    s32 result;

    set_script_flag_sbs32_pad34();
    init_okami_give_cape_state();
    set_current_entry_script_flag();
    if (apply_choice_flag_if_unblocked(set, entry_index) == 0) {
        reserve_no_town_sound_command();
        town_scene_root->services->town_seq_reserve(TOWN_STREAM_BAR, AUDIO_PLAY_SEQUENCE);
        result = 0;
    } else {
        set_script_flag_bit(F_sbs32_pad07);
        result = 1;
    }

    return result;
}
