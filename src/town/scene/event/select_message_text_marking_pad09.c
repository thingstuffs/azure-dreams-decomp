#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/dialogue/close_dialogue_data.h"


/* Selects a response string and triggers the event for selector 18. */
char *select_message_text_marking_pad09(struct TownObjectSet *entry, s32 entry_index, s32 selector_id)
{
    s32 saved_selector;
    u32 case_index;

    case_index = selector_id - 12;
    saved_selector = selector_id;
    switch (case_index) {
    case 7:
        return dialogue_close_default_script;
    case 6:
        set_script_flag_bit(F_sbs32_pad09);
        return bar_pad09_message;
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(selector_id);
    case 0:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
