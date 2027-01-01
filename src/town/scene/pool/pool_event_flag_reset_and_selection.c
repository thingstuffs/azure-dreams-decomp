/* Clear pool event flags and scan the rules in turn for the next eligible event. */
#include "town/scene/pool/event_rules_and_flags.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Return whether neither Fp_bibian_pool_event nor Fp_mia_pool_event is set. */
s32 are_pool_events_clear(void) {
    s32 result;
    s32 return_value;

    if (get_script_flag_mask(Fp_bibian_pool_event) == 0) {
        result = get_script_flag_mask(Fp_mia_pool_event);
        return_value = 1;
        if (result == 0) {
            return return_value;
        }
    }
    return_value = 0;
    return return_value;
}

/* Clears the seven pool event flags and F_sbs13_pad21, F_sbs13_pad13 and F_sbs13_pad24. */
void clear_pool_event_flags(void) {
    s32 rule_index;

    for (rule_index = 0; rule_index < POOL_EVENT_RULE_COUNT; rule_index++) {
        s32 event_flag = pool_event_dispatch_rules[rule_index].event_flag;

        clear_script_flag_bit(event_flag);
    }

    clear_script_flag_bit(F_sbs13_pad21);
    clear_script_flag_bit(F_sbs13_pad13);
    clear_script_flag_bit(F_sbs13_pad24);
}

/* Steps the event pool cursor and clears the pool flags; if the pool events are clear, sets the next matching rule's
 * event flag. */
void advance_town_events_and_dispatch_entry(void) {
    TownEntry *event_entry;
    TownProgressEntry *event_state;
    s32 checked_count;

    event_state = &town_scene_root->event_data[TOWN_EVENT_CURSOR_ENTRY];
    event_state->progress.event_index += 1;
    event_state->progress.event_index %= POOL_EVENT_RULE_COUNT;
    clear_pool_event_flags();

    if (are_pool_events_clear() != 0) {
        for (checked_count = 0; checked_count < POOL_EVENT_RULE_COUNT; checked_count++) {
            if ((get_script_flag_mask(pool_event_dispatch_rules[event_state->progress.event_index].condition_flag) !=
                 0) == (pool_event_dispatch_rules[event_state->progress.event_index].require_set != 0)) {
                event_entry = &pool_event_dispatch_rules[event_state->progress.event_index];
                set_script_flag_bit(event_entry->event_flag);
                break;
            }

            event_state->progress.event_index += 1;
            event_state->progress.event_index %= POOL_EVENT_RULE_COUNT;
        }

        if (event_state->progress.event_index != 5) {
            set_script_flag_bit(F_sbs13_pad21);
        }
        set_script_flag_bit(F_sbs13_pad13);
    }
}
