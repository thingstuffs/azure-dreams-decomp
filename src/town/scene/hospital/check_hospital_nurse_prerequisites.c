#include "town/scene/flags/event_checks.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"



/* Sets up the hospital's first nurse event; later returns 1 if the minikita flags pass, else 0. */
s32 check_hospital_nurse_prerequisites(void) {
    TownResourceContext *town;

    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);

    if (get_script_flag_mask(F_first_nurse_event) == 0) {
        town = town_scene_root;
        town->position->default_script = hospital_first_nurse_event_default_script;
        town->services->town_seq_reserve(TOWN_STREAM_HOSPITAL, AUDIO_PLAY_SEQUENCE);
        return 0;
    }

    if ((get_script_flag_mask(F_sbs16_top) != 0) &&
        (get_script_flag_mask(F_sbs16_pad00) == 0) &&
        (get_script_flag_mask(Ft_cheril_minikita) != 0)) {
        set_script_flag_bit(F_sbs16_pad05);
        return 1;
    }

    town_scene_root->services->town_seq_reserve(TOWN_STREAM_HOSPITAL, AUDIO_PLAY_SEQUENCE);
    return 0;
}
