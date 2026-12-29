#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

/* Clears F_hos_first_cheriru and F_hos_first_hush, reserves town stream 16 and returns 0. */
s32 clear_hospital_first_flags_and_reserve_stream(void) {
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    town_scene_root->services->town_seq_reserve(TOWN_STREAM_HOSPITAL, AUDIO_PLAY_SEQUENCE);
    return 0;
}
