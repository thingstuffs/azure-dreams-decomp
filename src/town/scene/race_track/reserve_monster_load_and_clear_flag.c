#include "slus/map_state.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/player/state.h"
#include "dungeon/actor.h"
/* Calls town service reserve_tw_mon_load with 2 and clears F_sbs10_pad30. */
void reserve_monster_load_and_clear_flag(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1) {
    town_scene_root->services->reserve_tw_mon_load(TOWN_LOAD_EXTRA_THEN_BASE);
    clear_script_flag_bit(F_sbs10_pad30);
}
