/* The same code as func_80875404, linked at another address. */
#include "town/scene/entry_conditions.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit/flag_test_imports.h"

#include "shared/object_node.h"

/* Call the indexed callback at the first failed value test or the end of the list. */
s32 dispatch_first_failed_entry(void)
{
    const EntryConditionTable *table;
    EntryConditionValues test_values;
    EntryConditionCallbacks callbacks;
    s32 choice_index;

    table = &devkit_first_failed_entry_conditions;
    test_values = table->tests;
    callbacks = table->branches;
    choice_index = 0;
    while (test_values.value[choice_index] != 0) {
        if (test_indexed_flag_bit_80700DC0(test_values.value[choice_index]) == 0) {
            break;
        }
        choice_index++;
    }
    return callbacks.callback[choice_index](choice_index);
}
