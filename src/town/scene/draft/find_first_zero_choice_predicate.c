#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/system.h"

#include "town/scene/flags/bitmap_test.h"
#include "town/data.h"

/* Clear the listed flag pairs when the bank bit is set or the repeat flag is clear. Test choices in order and return
 * the index of the first predicate that returns zero. */
s32 find_first_zero_choice_predicate(FlagPairObjectSet *set) {
    s32 choice_index;

    if (((set->flags >> OBJECT_SET_BANK_SHIFT) & 1) || test_event_flag_bit(repeat_entry_flag_id) == 0) {
        clear_listed_flag_pairs(set->flag_pairs, set->flag_pair_count);
    }
    choice_index = 0;
    while (set->choices.rows[choice_index].predicate(set, choice_index) != 0) {
        choice_index++;
    }
    return choice_index;
}
