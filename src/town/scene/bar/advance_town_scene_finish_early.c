#include "town/scene/flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

/* Return 1 on Frg_vivian_fine. While F_sbs32_pad31 is clear, set it and the default script; once it is set, return 1
 * on a passed entry check. Otherwise reserve town stream 15 and return 0. */
s32 advance_town_scene_finish_early(SceneObjectSet *set, s32 entry_index) {
    TownServiceTable *services;
    s32 sequence_id;

    set_script_flag_sbs32_pad34();
    if (get_script_flag_mask(Frg_vivian_fine) != 0) {
        set_script_flag_bit(F_sbs32_pad37);
        set_script_flag_bit(F_sbs32_pad20);
        return 1;
    }

    if (get_script_flag_mask(F_sbs32_pad31) == 0) {
        if (get_script_flag_mask(F_sbs32_pad32) != 0) {
            ScriptVariableBlock *position;
            set_script_flag_bit(F_sbs32_pad31);
            position = town_scene_root->position;
            position->default_script = bar_pad32_set_default_script;
        } else {
            ScriptVariableBlock *position;
            set_script_flag_bit(F_sbs32_pad31);
            position = town_scene_root->position;
            position->default_script = bar_pad32_clear_default_script;
        }
    } else {
        set_current_entry_script_flag();
        if (apply_choice_flag_if_unblocked(set, entry_index) != 0) {
            return 1;
        }
    }
    services = town_scene_root->services;
    sequence_id = TOWN_STREAM_BAR_ALTERNATE;
    services->town_seq_reserve(sequence_id, AUDIO_PLAY_SEQUENCE);
    return 0;
}
