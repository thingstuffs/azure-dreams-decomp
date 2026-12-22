#ifndef TOWN_MAP_TOWN_MAP_CALLS_H
#define TOWN_MAP_TOWN_MAP_CALLS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/map/body.h"


/* Town map routines that the town and the dungeon each link a copy of. */
s32 town_map_del(void);
s32 clear_town_map_status(void);
void run_map_object_callback(TownMapBody *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void write_town_map_resource_command(s32 entry_index);

#endif
