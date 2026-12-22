#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/player.h"
#include "town/player/state.h"

#include "shared/object_node.h"

/* Award the first unearned 5/10/20 milestone for one of the three counters and return its reward. */
void *award_next_unearned_milestone(s32 counter_id)
{
    s32 index;
    s32 count;
    s32 less;
    s16 result;
    s32 *base;
    MilestoneFlags *award_base;
    s32 *slot;
    MilestoneFlags *event_base;
    s16 *events;

    index = counter_id;
    if (index == 0x34) {
        index = 0;
    } else {
        if (index == 0x35) {
            index = 1;
        } else {
            index = 2;
        }
    }

    base = bar_milestone_award_levels;
    slot = &base[index];
    if (*slot == 0) {
        count = get_town_state_count();
        less = count < 5;
        if (less || (event_base = milestone_flag_ids,
                     events = event_base[index].ids,
                     get_script_flag_mask(events[0])) == 0) {
            award_base = milestone_flag_ids;
            set_script_flag_bit(award_base[index].ids[0]);
            result = 1;
            *slot = result;
        } else {
            less = count < 10;
            if (less || get_script_flag_mask(events[1]) == 0) {
                set_script_flag_bit(events[1]);
                result = 2;
                *slot = result;
            } else {
                less = count < 20;
                if (less || get_script_flag_mask(events[2]) == 0) {
                    set_script_flag_bit(events[2]);
                    result = 3;
                    *slot = result;
                } else {
                    result = 5;
                    if (get_script_flag_mask(F_veld_kill) != 0) {
                        *slot = 5;
                    } else {
                        *slot = 4;
                    }
                }
            }
        }
    }

    return milestone_response_table[index].rewards[bar_milestone_award_levels[index] - 1];
}

