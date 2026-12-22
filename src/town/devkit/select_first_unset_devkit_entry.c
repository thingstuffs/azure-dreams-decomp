#include "common.h"
#include "town/data.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/shop/state.h"


/* Find the first entry whose flag is clear and advance its step. */
s32 select_first_unset_devkit_entry(void)
{
    s32 index = 0;

    while (test_indexed_flag(devkit_uncached_step_flag_links[index].first) != 0) {
        index += 1;
    }
    return advance_devkit_entry_step_152(index);
}
