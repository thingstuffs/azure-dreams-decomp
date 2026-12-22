#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"
#include "town/scene/entry_conditions.h"

/* Call the indexed callback at the first failed value test or the end of the list. */
s32 call_devkit_callback_at_first_failure(void)
{
    const EntryConditionTable *table;
    EntryConditionValues test_values;
    EntryConditionCallbacks callbacks;
    s32 choice_index;

    table = &devkit_first_failure_conditions;
    test_values = table->tests;
    callbacks = table->branches;
    choice_index = 0;
    while (test_values.value[choice_index] != 0) {
        if (test_indexed_flag_bit(test_values.value[choice_index]) == 0) {
            break;
        }
        choice_index++;
    }
    return callbacks.callback[choice_index](choice_index);
}
