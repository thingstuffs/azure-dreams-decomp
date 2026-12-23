#ifndef DUNGEON_ENGINE_ENTITY_EFFECTS_H
#define DUNGEON_ENGINE_ENTITY_EFFECTS_H
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "shared/dir_step.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/tile_object.h"
#include "modules/dungeon_engine_entity_effects_abi_views.h"
#include "modules/dungeon_engine_entity_effects_storage.h"

extern u8 random_pickup_enabled;
extern s16 pickup_event_latch;
s32 find_first_empty_floor_item_slot(void);

#endif
