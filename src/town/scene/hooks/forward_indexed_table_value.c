/* The same code as func_80874D24, linked at another address. */
#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/hooks.h"


/* Pass the indexed table value to clear_indexed_flag_bit_unless_index_one. */
void forward_indexed_table_value(s32 index) {
    clear_indexed_flag_bit_unless_index_one(devkit_clearable_flag_bits[index]);
}

