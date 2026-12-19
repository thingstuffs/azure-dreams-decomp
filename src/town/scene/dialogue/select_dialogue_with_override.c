#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/dialogue.h"
#include "town/player/state.h"
#include "town/scene/flags.h"

/* Selects dialogue, then applies a script-flag response or state fallback when the table check passes. */
void *select_dialogue_with_flag_override(s32 speaker, s32 interaction, s32 dialogue_id) {
    void *dialogue;

    if (check_table_result_below_minus_47() != 0) {

        return &scene_result_fallback;
    }
    dialogue = apply_entry_position(&fur_shop_dialogue_override_entries, &scene_response_context, speaker, dialogue_id);
    if (resolve_entry_flag(&fur_shop_dialogue_override_entries, speaker, dialogue_id) != 0) {
        if (get_script_flag_mask(F_sbs22_pad29) != 0) {

            dialogue = &fur_shop_dialogue_flag_override_response;
        } else {
            dialogue = select_response_by_town_state_count(speaker, interaction, dialogue_id);
        }
    }
    return dialogue;
}
