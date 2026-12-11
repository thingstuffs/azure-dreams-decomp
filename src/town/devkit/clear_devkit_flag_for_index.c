#include "common.h"
#include "town/devkit.h"
#include "town/scene/flags.h"
#include "town/data.h"

/* Pass the indexed table value to clear_indexed_flag_bit. */
void clear_devkit_flag_for_index(s32 index) {
    clear_indexed_flag_bit(devkit_flag_ids[index]);
}

/* MECHANISM: Preserve the seed's 0x18 RA-only frame and direct call shape.
   Naming the literal table base D_80700BB4 selects the symbol+index lh macro,
   whose $at-first address add matches retail's commutative operand order. */
