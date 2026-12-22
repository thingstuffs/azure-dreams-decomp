#ifndef DUNGEON_TOWN_MAP_H
#define DUNGEON_TOWN_MAP_H

struct ObjectNodeHeader;
#include "common.h"
#include "town/map/building_grid_g00638.h"
#include "town/map/body.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "sdk/libgpu.h"
#include "slus/town_map_selection_data.h"
#include "town/map/state_ids_data.h"
#include "town/map/link_slots_data.h"
#include "town/scene/resource_request_data.h"
extern s32 town_resource_descriptors[218];
#include "town/data.h"
#include "engine/object.h"
#include "engine/node/registration.h"
#include "engine/window/params.h"
#include "town/map/state_data.h"

void process_pending_resource_load(void);
void write_resource_command(s32 value, s32 command);
s32 town_map_set(u8 *entries, s32 entry_count);
#include "town/map/town_map_calls.h"
void initialize_town_map_object_state(s32 mode, TownMapBody *parent, ObjectNodeHeader *init_context, WindowModel *model);
void advance_town_map_countdown_callback(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void lower_town_map_object_value_to_input(TownMapBody *state);
void lower_town_map_value_to_input(TownMapBody *body);
void raise_town_map_value_to_input(TownMapBody *actor);
void lower_town_map_value_and_resume_input(TownMapBody *body);
void handle_town_map_input(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void restore_town_map_input_state(TownMapBody *body);
#endif
