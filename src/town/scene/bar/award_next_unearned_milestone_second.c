#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/player.h"
#include "town/player/state.h"

#include "shared/object_node.h"
#include "shared/town_person_ids.h"

enum { BAR_FLOOR_20_FLAG_INDEX = 2 };

/* Return a hunter's line for the first 5, 10 or 20 floor tier not yet seen or reached; the tier is picked once and
 * cached. */
void *get_bar_milestone_reward(s32 person_id)
{
    s32 index;
    s32 deepest_floor;
    s16 result;
    s32 *base;
    MilestoneFlags *award_base;
    s32 *slot;
    MilestoneFlags *event_base;
    s16 *events;

    index = person_id;
    if (index == TOWN_PERSON_HUNTER_52) {
        index = 0;
    } else {
        if (index == TOWN_PERSON_HUNTER_53) {
            index = 1;
        } else {
            index = 2;
        }
    }

    base = bar_milestone_award_levels;
    slot = &base[index];
    if (*slot == 0) {
        deepest_floor = get_deepest_floor();
        if (deepest_floor < 5 || (event_base = milestone_flag_ids,
                          events = event_base[index].ids,
                          get_script_flag_mask(events[0])) == 0) {
            award_base = milestone_flag_ids;
            set_script_flag_bit(award_base[index].ids[0]);
            result = 1;
            *slot = result;
        } else {
            if (deepest_floor < 10 || get_script_flag_mask(events[1]) == 0) {
                set_script_flag_bit(events[1]);
                result = 2;
                *slot = result;
            } else {
                if (deepest_floor < 20 || get_script_flag_mask(events[BAR_FLOOR_20_FLAG_INDEX]) == 0) {
                    set_script_flag_bit(events[BAR_FLOOR_20_FLAG_INDEX]);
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

