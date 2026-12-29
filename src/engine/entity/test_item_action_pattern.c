#include "common.h"
#include "shared/def_table.h"
#include "engine/entity.h"

/* Return 1 if bits 0 and 1 of the spell's element_flags equal bits 4 and 5, else 0. */
s32 test_spell_element_pattern(s16 entry_id) {
    u32 element_flags = spell_definitions[entry_id].element_flags;
    return ((element_flags ^ (element_flags >> 4)) & 3) == 0;
}
