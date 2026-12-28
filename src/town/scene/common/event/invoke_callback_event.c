#include "common.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"



/* Reserve town stream 17. */
void invoke_callback_event_11(void) {
    town_scene_root->services->town_seq_reserve(0x11, 0x200);
}
