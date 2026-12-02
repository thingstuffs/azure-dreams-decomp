/* Relinked copy of town/func_80874D24 (func_80874D24.c); retail differs only at relocation sites. */
#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/hooks.h"


/* Pass the indexed table value to clear_indexed_flag_bit_unless_index_one. */
void forward_indexed_table_value(s32 index) {
    clear_indexed_flag_bit_unless_index_one(*(s16 *)(devkit_clearable_flag_bits + (index * 2)));
}

/* MECHANISM: Preserve the seed's 0x18 RA-only frame and direct call shape.
   Naming the literal table base devkit_clearable_flag_bits selects the symbol+index lh macro,
   whose $at-first address add matches retail's commutative operand order. */
