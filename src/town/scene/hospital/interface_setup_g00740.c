#include "town/scene/interface_setup_g00740.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "shared/town_root.h"

/* Returns the hospital's response for the speaker, from the one of three groups that hospital_random_entry_index
 * selects. */
void *select_hospital_response_by_random_index(SceneObjectSet *set, s32 unusedValue, s32 person_id) {
    s32 entryIndex;
    s32 twiceEntryIndex;
    s32 index_or_offset;
    index_or_offset = hospital_random_entry_index;
    entryIndex = index_or_offset - (index_or_offset / 3) * 3;
    twiceEntryIndex = entryIndex << 1;
    index_or_offset = entryIndex + twiceEntryIndex;

    return update_entry_flags_and_get_response(
        hospital_random_response_entries + index_or_offset,
        hospital_position_required_flags,
        set,
        person_id);
}

/* Picks a random hospital entry, clears F_hos_first_cheriru and F_hos_first_hush and calls the scene service
 * town_seq_reserve. */
s32 reset_hospital_flags_and_pick_entry(void) {
    hospital_random_entry_index = town_scene_root->services->rand_sn(3);
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    town_scene_root->services->town_seq_reserve(0x10, 0x200);
    return 0;
}
