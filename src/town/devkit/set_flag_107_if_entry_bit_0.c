#include "common.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit.h"

/* Set step flag 0x107 when bit 0 of the entry is set. */
void set_flag_107_if_entry_bit_0(s32 group, s32 slot) {
    if (devkit_group_slot_ready_table[group][slot].flags & 1) {
        set_indexed_flag(DEVKIT_GATED_STEP);
    }
}
