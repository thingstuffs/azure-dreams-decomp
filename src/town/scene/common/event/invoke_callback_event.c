#include "common.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"



/* Invoke the town callback with event 0x11 and value 0x200. */
s32 invoke_callback_event_11(void) {
    return town_scene_root->services->town_seq_reserve(0x11, 0x200);
}
