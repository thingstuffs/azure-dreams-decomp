/* Initialize the global interface and select its byte entry. */
#include "town/scene/interface_setup_g00740.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "shared/town_root.h"

/* Calls func_800181C8 with the selected 24-byte entry and two forwarded values. */
void *apply_selected_entry_position(SceneObjectSet *firstValue, s32 unusedValue, s32 secondValue) {
    s32 entryIndex;
    s32 twiceEntryIndex;
    s32 thriceEntryIndex;
    thriceEntryIndex = hospital_random_entry_index;
    entryIndex = thriceEntryIndex - (thriceEntryIndex / 3) * 3;
    twiceEntryIndex = entryIndex << 1;
    thriceEntryIndex = entryIndex + twiceEntryIndex;

    return apply_entry_position(
        hospital_random_response_entries + thriceEntryIndex,
        scene_request_context,
        firstValue,
        secondValue);
}

/* Runs the global interface setup sequence and saves its initial result. */
s32 reset_hospital_flags_and_pick_entry(void) {
    hospital_random_entry_index = town_scene_root->services->rand_sn(3);
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    town_scene_root->services->town_seq_reserve(0x10, 0x200);
    return 0;
}
