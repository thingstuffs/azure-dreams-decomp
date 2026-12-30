#ifndef DUNGEON_ACTOR_ENTITY_SPAWN_LOAD_H
#define DUNGEON_ACTOR_ENTITY_SPAWN_LOAD_H
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
/* Picks a dungeon spawn tile, and loads the actor that replaces another and gives it the other's familiar slot. */

#include "common.h"
#include "dungeon/actor/sprite_resource_completion_data.h"
#include "engine/texture/sprite_resource_base_data.h"
#include "dungeon/monster/monster_resource_slots.h"
#include "shared/dungeon_floor.h"
#include "shared/slus_cd_callback.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_effect_status.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/game_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/system/random.h"


/* Bytes of an actor record that the staged replacement of a party member copies to the new actor: all before its action
 * callback. */
enum { ACTOR_STATE_COPY_SIZE = 0x8C };

typedef MonsterFactory SpawnFunc;

#include "engine/cd/cd_command_queue.h"
#include "engine/entity.h"
#include "engine/node.h"
#include "engine/resource.h"
#include "engine/graphics.h"
#include "engine/texture/sprite_resources.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/resource_queue_image_data.h"
#include "dungeon/actor/entity_resource_read_complete.h"
#include "shared/dungeon_image_buffer.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#endif
