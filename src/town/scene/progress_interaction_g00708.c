/* Prepare progress interactions. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_80470808, PD:town/image_3ef000:8001B718. */
#include "town/scene/progress_interaction_g00708.h"
#include "town/scene.h"
#include "town/player/state.h"

void mark_progress_state_ready(void) {
    town_scene_root->event_data[TOWN_PROGRESS_CHOICE_ENTRY].value = 1;
}

/* Installs an indexed interaction handler and data once, sets its flag, and marks the state ready. */
s32 install_progress_interaction_once(S_80017824_0 *obj, s32 index) {
    s32 offset;
    S_80017824_1 *entry;

    if ((get_script_flag_mask(F_sbs04_pad03) == 0) && (check_progress_interaction_accepted() != 0)) {
        set_script_flag_bit(F_sbs04_pad03);
        offset = index * 0x10;
        ((S_80017824_2 *)((offset + obj->unk_10)))->handler = select_interaction_result_with_refresh;
        entry = offset + obj->unk_10;
        entry->unk_08 = &accepted_progress_interaction_data;
        mark_progress_state_ready();
    }
    return 0;
}

/* Installs the first interaction handler once, then selects the follow-up handler and dispatches it. */
s32 install_progress_interaction_or_apply(S_800178B4_0 *menu, s32 index) {
    s32 offset;
    s32 offset2;
    S_800178B4_2 *slot;

    if ((get_script_flag_mask(F_sbs04_pad03) == 0) && (check_progress_interaction_accepted() != 0)) {
        SceneHandler3 handler;
        s32 slot_addr;

        set_script_flag_bit(F_sbs04_pad03);
        offset = index * 0x10;

        slot_addr = offset + menu->unk_10;
        handler = select_interaction_result_with_refresh;
        ((S_800178B4_1 *)slot_addr)->handler = handler;
        slot = offset + menu->unk_10;
        slot->unk_08 = &accepted_progress_interaction_data;
        mark_progress_state_ready();
        return 0;
    }
    if (get_script_flag_mask(F_sbs04_pad03) != 0) {
        offset2 = index * 0x10;
        ((S_800178B4_3 *)((offset2 + menu->unk_10)))->handler = lookup_entry_with_fallback_e;
        ((S_800178B4_3 *)((offset2 + menu->unk_10)))->unk_08 = &follow_up_progress_interaction_data;
    }
    set_script_flag_bit(menu->unk_18);
    return apply_selected_entry_values(menu, index);
}
