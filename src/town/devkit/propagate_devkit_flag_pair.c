#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/shop/state.h"
#include "town/scene/flags.h"
#include "town/data.h"

/* Propagate the first table's flag to the second table's flag, then set the first. */
void propagate_devkit_flag_pair(s32 index) {
    if (test_indexed_flag_bit_80700DC0(devkit_propagation_source_flag_ids[index]) != 0) {
        set_linked_flag_80700d1c(devkit_propagation_target_flag_ids[index]);
    } else {
        clear_indexed_flag_bit_unless_index_one(devkit_propagation_target_flag_ids[index]);
    }
    set_linked_flag_80700d1c(devkit_propagation_source_flag_ids[index]);
}
