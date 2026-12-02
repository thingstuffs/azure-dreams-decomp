/* Initialize the global interface and select its byte entry.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/ll34_594800_80016000:80018FB4.
 * Only the strong PD gap is included; complete file edges remain unknown.
 */
#include "town/scene/interface_setup_g00740.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "shared/town_root.h"

/* Calls func_800181C8 with the selected 24-byte entry and two forwarded values. */
void apply_selected_entry_position(TownObjectSet *firstValue, s32 unusedValue, s32 secondValue) {
    s32 entryIndex;
    s32 twiceEntryIndex;
    s32 thriceEntryIndex;
    thriceEntryIndex = hospital_random_entry_index;
    entryIndex = thriceEntryIndex - (thriceEntryIndex / 3) * 3;
    twiceEntryIndex = entryIndex << 1;
    thriceEntryIndex = entryIndex + twiceEntryIndex;

    apply_entry_position(
        hospital_random_response_entries + thriceEntryIndex,
        &scene_request_context,
        firstValue,
        secondValue);
}

/* Runs the global interface setup sequence and saves its initial result. */
s32 reset_hospital_flags_and_pick_entry(void) {
    hospital_random_entry_index = ((S_func_80016D74_2 *)
        ((Rec_D_80016000 *)
         ((S_func_80016D74_0 *)((s8 *)(&town_scene_root)))->unk_00)->services)->unk_54(3);
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    ((S_func_80016D74_2 *)
        ((Rec_D_80016000 *)
         ((S_func_80016D74_0 *)((s8 *)(&town_scene_root)))->unk_00)->services)->unk_2F8(0x10, 0x200);
    return 0;
}
