#include "common.h"
#include "town/scene/resource.h"
#include "town/scene/resource_request_data.h"
#include "dungeon/actor.h"

/* reserve_tw_mon_load: store the town monster load reservation value. */
void reserve_tw_mon_load(s32 request) { town_resource_request = request; }
