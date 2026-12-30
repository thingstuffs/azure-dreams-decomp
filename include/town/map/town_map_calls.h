#ifndef TOWN_MAP_TOWN_MAP_CALLS_H
#define TOWN_MAP_TOWN_MAP_CALLS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/map/body.h"

struct ObjectNodeHeader;
struct WindowModel;

/* Town map routines that the town and the dungeon each link a copy of. */
s32 town_map_set(u8 *entries, s32 entry_count);
s32 town_map_del(void);
s32 clear_town_map_status(void);
void run_map_object_callback(TownMapBody *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void write_resource_command(u8 *text, s32 command);
void write_town_map_resource_command(s32 entry_index);
void handle_town_map_input(TownMapBody *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void restore_town_map_input_state(TownMapBody *body);
void init_town_map_object_state(s32 mode, TownMapBody *parent, struct ObjectNodeHeader *object,
                                struct WindowModel *model);
void create_map_row_packing_task(void);

#endif
