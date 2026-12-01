#include "common.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/scene.h"



extern void func_80700BD8(s32 code);

/* If the slot's ready bit is set, post code 0x107. */
void post_slot_ready_code(s32 group, s32 slot) {
    if (D_80700734[group][slot].flags & 1) {
        func_80700BD8(0x107);
    }
}
