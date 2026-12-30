#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "dungeon/actor.h"

void reserve_town_monster_load_two(struct MapRuntimeState *unused_transition, struct CdReadCommand *unused_map_data) {
    town_scene_root->services->reserve_tw_mon_load(TOWN_LOAD_EXTRA_THEN_BASE);
}
