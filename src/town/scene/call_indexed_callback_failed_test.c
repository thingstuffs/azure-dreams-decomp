#include "town/scene/entry_conditions.h"
#include "town/scene.h"
#include "town/devkit.h"

/* Call page 2's callback for the first clear flag of its list, or for the end of the list. */
s32 call_page_2_callback_at_first_clear_flag(void)
{
    const EntryConditionTable *table;
    EntryConditionValues test_values;
    EntryConditionCallbacks callbacks;
    s32 choice_index;

    table = &indexed_failed_test_conditions;
    test_values = table->tests;
    callbacks = table->branches;
    choice_index = 0;
    while (test_values.value[choice_index] != 0) {
        if (test_indexed_flag(test_values.value[choice_index]) == 0) {
            break;
        }
        choice_index++;
    }
    return callbacks.callback[choice_index](choice_index);
}
