#ifndef MODULES_TOWN_PLAYER_INIT_H
#define MODULES_TOWN_PLAYER_INIT_H
#include "shared/town_handler_entries.h"
#include "town/scene/corrected_probe_samples_data.h"
struct SpriteFrameState;

#include "town/player/record.h"
#include "slus/town_map_selection_data.h"
#include "town/shop/item_lookup.h"
#include "town/scene/list_setup.h"
#include "town/system/collision/motion_list_colliders.h"
#include "town/person/position.h"
#include "town/player/coordinates.h"


struct ObjectPosition;
#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "town/scene/collision.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/position_query.h"
#include "shared/tile_object.h"



void initialize_scene_for_mode(void);
void sync_player_swimsuit_sprite_and_run_init(void);
void set_player_reset_frames(void);
void plt_init_sleep_set(void);
void initialize_scene_render_state(void);
void initialize_scene_render_object(void);
s32 to_camera_zero_00(void);
void center_camera_angle_by_player_y(struct ObjectPosition *position);
#include "town/player.h"

#include "engine/object.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/node/registration.h"
#include "town/person/object.h"
#include "town/map/position.h"
#include "town/player/object.h"
#include "town/scene/resource/resource_install_g00520.h"
#include "engine/resource.h"
#include "engine/texture.h"
#include "engine/graphics.h"
#include "town/player/sprite_attachment_overlap_box.h"



extern s32 camera_turn_lock[];
extern s32 camera_height_mode[];

#include "town/data.h"





#include "town/system/collision/collider_overlap_tests.h"
#include "shared/town_handler.h"

#endif
