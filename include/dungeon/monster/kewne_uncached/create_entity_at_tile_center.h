#ifndef MODULE_DUNGEON_OVL_12C50AC_H
#define MODULE_DUNGEON_OVL_12C50AC_H
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "sdk/libgte.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/texture.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_floor.h"



#include "dungeon/actor/active_action_data.h"
void update_actor_scripts_and_motion(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite_in);

/* Creates and initializes an entity at the center of the specified tile. */

#include "shared/dir_step.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "sdk/abs.h"

#include "engine/entity/effect_slots.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

extern u8 kewne_uncached_one_shot_script[16];
extern u8 kewne_explains_run_script[16];
extern u8 kewne_explains_turn_script[16];
extern u8 kewne_explains_equip_script[16];
extern u8 kewne_explains_lift_script[16];
extern u8 kewne_explains_traps_script[16];
extern u8 kewne_explains_egg_script[16];
extern u8 kewne_explains_ball_script[16];
extern u8 kewne_explains_abilities_script[16];
extern u8 kewne_explains_height_script[16];
extern u8 kewne_explains_camera_script[16];
extern u8 kewne_explains_map_script[16];
extern u8 kewne_explains_food_script[16];
extern u8 kewne_explains_wait_script[16];
extern u8 kewne_explains_commands_script[16];
extern u8 kewne_uncached_near_pulunpa_script[16];
/* The script caches two consecutive action IDs and the node selected by find_pulunpa_in_ring. */
extern s16 script_motion_phase;
extern s16 prev_script_motion_phase;
extern ObjectNodeHeader *scripted_status_target;
#include "dungeon/monster/kewne_uncached.h"
extern ActorActionHandler kewne_uncached_callbacks[];

/* Updates actor events, behavior, movement, and sprite height and facing. */

#endif
