#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"

/* Runs town service callback_084 with zero. */
void dispatch_state_entry_event_8(void) {
    town_scene_root->services->callback_084(0);
}
