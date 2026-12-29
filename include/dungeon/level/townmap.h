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
#include "town/scene/resource_queue_data.h"
#include "town/data.h"
#include "engine/object.h"
#include "engine/node/registration.h"
#include "engine/window/params.h"
#include "town/map/state_data.h"

void process_pending_resource_load(void);
#include "town/map/resource.h"
#include "town/map/town_map_calls.h"
void lower_town_map_y_rotation_to_input_slowly(TownMapBody *body);
void lower_town_map_y_rotation_to_input(TownMapBody *body);
void raise_town_map_x_rotation_to_input(TownMapBody *body);
void lower_town_map_x_rotation_to_input(TownMapBody *body);

/* town_map_status gates input and selects the callback after a map script. */
enum TownMapStatus {
    TOWN_MAP_INPUT = 0, /* Enable the map input handler */
    TOWN_MAP_SCRIPT = 1, /* Suspend input while the confirm or cancel script runs */
    TOWN_MAP_CLOSING = 0xFF, /* Switch to the closing countdown when the map is deleted */
};

#endif
