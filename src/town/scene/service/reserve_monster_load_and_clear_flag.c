#include "slus/map_state.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/player/state.h"
/* Dispatches mode 2, then invokes the handler for 0x596. */
void reserve_monster_load_and_clear_flag(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1) {
    town_scene_root->services->reserve_tw_mon_load(2);
    clear_script_flag_bit(F_sbs10_pad30);
}
