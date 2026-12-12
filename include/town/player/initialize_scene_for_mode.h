#ifndef MODULES_TOWN_PLAYER_INIT_H
#define MODULES_TOWN_PLAYER_INIT_H
#include "town/scene/corrected_probe_samples_data.h"
struct SpriteFrameState;

#include "town/player/record.h"
#include "slus/town_map_selection_data.h"
#include "town/shop/item_lookup.h"
#include "town/scene/list_setup.h"
#include "town/scene/secondary_object_list_g00528.h"
#include "town/person/position.h"
#include "town/player/coordinates.h"


struct ObjectPosition;
#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "town/scene/collision.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/position_query.h"
#include "shared/tile_object.h"

typedef void (*func_80092C9C_ObjectCallback)(void *, s32, s32);


void initialize_scene_for_mode(void);
void synchronize_mode_and_pending_callback(void);
void initialize_global_scene_record(void);
void plt_init_sleep_set(void);
void initialize_scene_render_state(void);
void initialize_scene_render_object(void);
s32 to_camera_zero_00(void);
void clear_record_state_or_update(struct ObjectPosition *record);
#include "town/player.h"

#include "engine/object.h"
#include "slus.h"
#include "engine/node/registration.h"
#include "town/person/object.h"
#include "town/map/position.h"
#include "town/player/object.h"
extern void submit_object_resource_data(void *owner);
extern void store_position_and_compute_delta(ObjectPosition *position);
#include "engine/resource.h"
#include "engine/texture.h"
#include "engine/graphics.h"
#include "town/player/fallback_handler_position_g00541.h"

extern s32 loaded_sprite_bundle_attributes;


extern u8 town_position_reference_state[];
extern s32 camera_turn_lock[];
extern s32 camera_height_mode[];

#include "town/data.h"
extern s32 player_reset_direction_frames;
extern u8 window_node_list_storage[];


extern s16 town_scene_effect_flips[];



#include "town/scene/active_object_overlap_g00529.h"
#include "shared/town_handler.h"
extern CollisionBounds view_reference_bounds;

#endif
