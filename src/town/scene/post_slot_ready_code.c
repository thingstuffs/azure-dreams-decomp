#include "town/shop/state.h"
#include "common.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/scene.h"
#include "town/data.h"

/* If the slot's ready bit is set, post code 0x107. */
void post_slot_ready_code(s32 group, s32 slot) {
    if (devkit_group_slot_ready_table[group][slot].flags & 1) {
        set_indexed_flag(0x107);
    }
}
