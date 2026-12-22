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
void update_actor_scripts_and_motion(ActorRecord *actor_in, ObjectPosition *motion_in, SpriteFrameState *sprite_in);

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
extern u8 kewne_spawn_pool_script[16];
extern u8 kewne_script_flag_bit_2_pool_script[16];
extern u8 kewne_script_flag_bit_4_pool_script[16];
extern u8 kewne_script_flag_bit_5_pool_script[16];
extern u8 kewne_script_flag_bit_6_pool_script[16];
extern u8 kewne_script_flag_bit_7_pool_script[16];
extern u8 kewne_script_flag_bit_8_pool_script[16];
extern u8 kewne_script_flag_bit_9_pool_script[16];
extern u8 kewne_script_flag_bit_10_pool_script[16];
extern u8 kewne_script_flag_bit_11_pool_script[16];
extern u8 kewne_script_flag_bit_12_pool_script[16];
extern u8 kewne_script_flag_bit_13_pool_script[16];
extern u8 kewne_script_flag_bit_14_pool_script[16];
extern u8 kewne_script_flag_bit_15_pool_script[16];
extern u8 kewne_uncached_near_pulunpa_script[16];
/* The script caches two consecutive action IDs and the node selected by find_pulunpa_in_ring. */
extern s16 script_motion_phase;
extern s16 prev_script_motion_phase;
extern ObjectNodeHeader *scripted_status_target;
typedef struct {
    u16 directions[8];
} KewneFacingRemap;
extern KewneFacingRemap kewne_uncached_anchor_facing_remap;
#include "dungeon/monster/kewne_uncached.h"
extern ActorActionHandler kewne_uncached_callbacks[];

#define event_base ((u8 *)((u8 *)(&reference_tile_object)))
#define position_base ((u8 *)((u8 *)(&view_reference_entity)))

/* Updates actor events, behavior, movement, and sprite height and facing. */

#endif
