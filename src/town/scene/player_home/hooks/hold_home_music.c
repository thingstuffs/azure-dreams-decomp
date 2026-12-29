#include "slus/map_state.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/object.h"

/* The map change passes the pending state and the destination descriptor. */
void hold_home_music(struct MapRuntimeState *unused_transition, struct CdReadCommand *unused_descriptor) {
    town_scene_root->services->set_no_change_seq(0);
}
