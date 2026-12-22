#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/devkit.h"
#include "town/scene/flags.h"
#include "town/data.h"


/* Copy the page's first flag into its second flag, then set the first flag. */
void propagate_devkit_page_flag_pair(s32 index)
{
    if (test_indexed_flag_bit(devkit_page_source_flags[index]) != 0) {
        set_indexed_flag_bit(devkit_page_target_flags[index]);
    } else {
        clear_indexed_flag_bit(devkit_page_target_flags[index]);
    }
    set_indexed_flag_bit(devkit_page_source_flags[index]);
}
