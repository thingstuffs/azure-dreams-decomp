#include "common.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"



/* Reserve town stream 17. */
void reserve_town_stream_11(void) {
    town_scene_root->services->town_seq_reserve(0x11, 0x200);
}
