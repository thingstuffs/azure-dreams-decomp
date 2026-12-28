#ifndef MODULE_DUNGEON_OVL_CD7000_H
#define MODULE_DUNGEON_OVL_CD7000_H
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/dungeon_height_query.h"
#include "engine/node.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "shared/dungeon_image_buffer.h"
struct ActorRecord;
#include "shared/dungeon_effect_status.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
struct ObjectPosition;
struct ObjectPosition;
#include "dungeon/system.h"
#include "engine/texture.h"
#include "shared/sprite_frame_state.h"


struct ObjectPosition;
struct SpriteFrameState;
#include "common.h"
#include "dungeon/modules.h"
#include "dungeon/actor.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/tile_object.h"
#include "m2c_compat.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/def_table.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"


#include "dungeon/monster/block/expand_shrink_effect.h"
#include "dungeon/system/random.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
























































































































/* Update an effect's color phases, burst, movement, and remaining lifetime. */

















#include "modules/control_cd.h"
#include "sdk/memory.h"
















/* Advances the actor transition through turning, color blending, effects, and model replacement. */

typedef void (*CL_CD7000_8017523C_ActionCallback)(void *,void *,void *,void *);

/* Resume the action dispatcher after the resident action completes. */

typedef void (*CL_CD7000_80175274_ActionCallback)(void *,void *,void *,void *);

/* Resume the action dispatcher after the resident action completes. */
#include "dungeon/data.h"
extern u8 block_slot_a_move_direction_frames[];
extern u8 block_slot_a_direction_frames[];
extern u8 block_slot_a_hurt_direction_frames[8];
extern u8 block_slot_a_hop_start_direction_frames[8];
extern u8 block_slot_a_hop_direction_frames[];
extern u8 block_slot_a_landing_direction_frames[];
extern u8 block_slot_a_attack_direction_frames[];
extern u8 block_slot_a_defeat_direction_frames[];
extern u8 block_slot_a_spell_direction_frames[8];
extern u8 block_slot_a_reset_direction_frames[8];
extern u8 block_slot_a_sleep_direction_frames[];
extern u8 cd7000_status_frames[];
extern s32 block_slot_a_image_commands;
extern s16 block_slot_a_linked_effect_initial_state;
extern s32 block_slot_a_replacement_effect_offsets[];
extern SpritePartTexture block_slot_a_gray_sprite_source;
extern u8 block_slot_a_ring_segment_source[12];
extern ActorActionHandler block_slot_a_callbacks[];
extern SpritePartTexture block_slot_a_spell_sprite_source;
extern u8 block_slot_a_image_load_done;
extern u8 block_slot_a_cue_seek_done;
extern void *block_slot_a_replacement_source_word;
#include "engine/graphics.h"
#include "dungeon/monster/action_entries.h"
#include "engine/node/registration.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/item.h"
#include "dungeon/item/position.h"
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/item/actor_target.h"
struct ObjectNodeHeader;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/actor/motion.h"


#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
#include "dungeon/actor/state.h"
/* Retail banks use the signed-halfword height-query return view; this
 * is the existing certified fa7000 contract, not a per-function flag. */

void func_8014C87C(ObjectNodeHeader *object, ActorRecord *owner, struct ObjectPosition *source_coords);
void update_growing_rotating_fade_slot_a(ExpandShrinkEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *visual);
struct ActorRecord *spawn_block_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void dispatch_block_turn_actions_slot_a(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_block_path_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_begin_block_attack_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_block_attack_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);
s16 resolve_block_turn_choice_slot_a(struct ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void finish_block_tile_move_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_hop_slot_a(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_block_linked_motion_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_block_recoil_slot_a(ActorRecord *body, struct ObjectPosition *motion, struct SpriteFrameState *sprite, ActorRecord *entity);
void update_block_defeat_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_hop_shrink_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_removal_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void finish_block_hop_grow_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_sleeping_grounded_monster_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_block_mp_recovery_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity_in);
void update_block_parent_motion_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_block_thrown_travel_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_block_terrain_move_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_random_warp_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void finish_block_fade_in_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void begin_block_replacement_slot_a(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_render_state, ActorRecord *entity);
void update_block_replacement_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_block_floor_trap_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *sprite,ActorRecord *entity);
void finish_block_action_flag_slot_a(ActorRecord *body,ObjectPosition *position,SpriteFrameState *sprite,ActorRecord *entity);
#endif
