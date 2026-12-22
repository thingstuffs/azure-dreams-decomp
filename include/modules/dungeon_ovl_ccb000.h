#ifndef MODULE_DUNGEON_OVL_CCB000_H
#define MODULE_DUNGEON_OVL_CCB000_H
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "engine/graphics/select_sprite_entry_api.h"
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
#include "records/Rec_func_800A9E70_arg0.h"
#include "records/Rec_D_80082E80.h"
#include "shared/def_table.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"


#include "dungeon/monster/block/expand_shrink_effect.h"


/* Expands and brightens the effect, then shrinks and fades it until expiration. */




/* Spawn this overlay's effect object: allocate it, fill its two parts from the attributes and arm its handlers. */



/* Runs entity callbacks, updates monster facing, and applies motion and floor collision. */



























/* Advance the action dispatcher and select the actor's next movement or animation state. */





/* Advances the entity along its stored path and updates movement state. */

/* Selects a movement direction and updates the actor's position and movement state.
 * body: the movement record (action_state_flags holds the turn flags, route_room the room the actor routes toward);
 * sprite: its tile is the grid cell the actor stands on; actor_data: the actor. */




/* Select the overlay animation for the camera-relative facing and enter action 16. */


/* Checks whether the actor can transition and starts its directional effect. */









/* Finish the pending action, restore animation, and advance its entity countdown. */







/* Update entity state and flags according to the state query result. */



















/* Updates tile movement and height interpolation, then finalizes the action when its timer expires. */





/* Run this action and restore the main state CL_CCB000_80172944_handler after completion. */


/* Advances a timed actor animation and performs its completion cleanup. */





/* Advance the actor's item action, spawn its effect, and restore its position when finished. */

/* Advance the action wait states, then reset motion and switch scripts. */



/* Delegate this action to its resident implementation. */



/* Delegate this action to its resident implementation. */



/* Delegate this action to its resident implementation. */




/* Run this action and restore the main state CL_CCB000_80173364_handler when it completes. */




/* Advances the actor_in action state and updates its directional animation. */


/* Updates actor state, directional animation, and the shared transition counter. */







/* Restore the main action handler after movement, or select its fallback animation. */





/* Run this action and restore the main state CL_CCB000_80173B00_handler after completion. */




/* Run this action and restore the main state CL_CCB000_80173B64_handler when it completes. */




/* Run this action and restore the main state CL_CCB000_80173B9C_handler when it completes. */




/* Run this action and restore the main state CL_CCB000_80173BD4_handler when it completes. */

/* Fade the primitive color and flag the effect when its countdown expires. */



/* Creates an effect at an offset from the source position with randomized rotation. */

/* Projects a quad and adds it to the ordering table when visible. */





/* Render every point in the linked effect chain. */


/* Update an effect's color phases, burst, movement, and remaining lifetime. */





extern void *memcpy(void *, const void *, u32);

/* Create three bands of eight effect segments around the supplied position. */






/* Enter action 23, then release the state CL_CCB000_80174B3C_handler when the entity action completes. */

/* Processes input, then blends three state channels toward 0x80 and marks completion. */








s32 Control_CD();
















/* Advances the actor transition through turning, color blending, effects, and model replacement. */

typedef void (*CL_CCB000_8017523C_ActionCallback)(void *,void *,void *,void *);

/* Resume the action dispatcher after the resident action completes. */

typedef void (*CL_CCB000_80175274_ActionCallback)(void *,void *,void *,void *);

/* Resume the action dispatcher after the resident action completes. */
#include "dungeon/data.h"
extern u8 dungeon_resource_buffer[];
extern u8 block_slot_c_frame_set_2[];
extern u8 block_slot_c_direction_frames[];
extern u8 block_slot_c_hurt_direction_frames[8];
extern u8 block_slot_c_hop_start_direction_frames[8];
extern u8 block_slot_c_hop_direction_frames[];
extern u8 block_slot_c_landing_direction_frames[];
extern u8 block_slot_c_attack_direction_frames[];
extern M2C_UNK block_slot_c_defeat_direction_frames;
extern u8 block_slot_c_spell_direction_frames[8];
extern u8 block_slot_c_frame_set[8];
extern u8 ccb000_frame_set_1[];
extern u8 ccb000_status_frames[];
extern s32 block_slot_c_image_commands;
extern s16 block_slot_c_linked_effect_initial_state;
extern s32 block_slot_c_replacement_effect_offsets[];
extern SpritePartTexture block_slot_c_gray_sprite_source;
extern u8 block_slot_c_ring_segment_source[12];
extern ActorActionHandler block_slot_c_callbacks[];
extern SpritePartTexture block_slot_c_spell_sprite_source;
extern u8 block_slot_c_image_load_done;
extern u8 block_slot_c_effect_load_done;
extern void *block_slot_c_replacement_source_word;
extern ObjectNodeHeader *allocate_list_node(s32, void *);
#include "engine/graphics.h"
#include "dungeon/monster/action_entries.h"
#include "engine/node/registration.h"
extern void unlink_node(void *node);
extern void select_sprite_entry(void *, s16, s16);
extern s32 lookup_masked_byte_table(ActorRecord *actor);
#include "dungeon/level/unlink_entity_node_api.h"
extern void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
extern void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
extern s16 check_movement_clearance_and_height(s16,void *,void *,s32);
extern ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
#include "dungeon/item/find_active_rect_containing_point_api.h"
extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/item.h"
extern s16 get_actor_height_difference(struct ActorRecord *left_actor, struct ActorRecord *right_actor);
#include "dungeon/item/position.h"
extern s32 update_actor_proximity_flag(struct SpriteFrameState *sprite, struct ActorRecord *actor, s32 lower_limit, s32 upper_limit, s8 *result);
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
extern s16 try_claim_dungeon_action_slot(ActorRecord *actor);
#include "dungeon/player/object/action_state.h"
#include "dungeon/item/actor_target.h"
extern s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
s16 set_or_clear_actor_status_slot(ActorRecord *owner, s8 id, s8 value);
extern s32 generate_random_value(); /* Unprototyped: zero or one ignored argument; retail overwrites the first argument. */
struct ObjectNodeHeader;
extern void initialize_actor_sprite_and_animation(struct ObjectNodeHeader *, struct ObjectPosition *, struct SpriteFrameState *, s32);
#include "dungeon/actor/lifecycle.h"
extern void begin_pushed_actor_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor_in);
#include "dungeon/actor/motion.h"


#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
#include "dungeon/actor/state.h"
/* Retail banks use the signed-halfword height-query return view; this
 * is the existing certified fa7000 contract, not a per-function flag. */

void initialize_block_sprite_copy_slot_c(ObjectNodeHeader *object, ActorRecord *owner, ObjectPosition *source_coords);
void *spawn_block_slot_c(s16 spawn_flags, s16 attr_a, s16 attr_b, s32 attr_c);
void dispatch_block_turn_actions_slot_c(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_block_path_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_block_move_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);
s32 try_begin_block_attack_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_block_attack_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);
s32 check_block_action_ready_slot_c(struct ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void update_block_hop_slot_c(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_block_linked_motion_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_block_spell_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_block_value_reaction_slot_c(ActorRecord *body, struct ObjectPosition *motion, struct SpriteFrameState *sprite, ActorRecord *entity);
void update_block_defeat_slot_c(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_hop_shrink_slot_c(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_removal_slot_c(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void finish_block_hop_grow_slot_c(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_status_animation_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_block_mp_recovery_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity_in);
void update_block_parent_motion_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_block_thrown_travel_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_block_terrain_move_slot_c(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void finish_block_spinning_fall_slot_c(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void finish_block_fade_in_slot_c(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void spin_and_fade_gray_sprite_slot_c(TimedPrimitiveFade *effect, s32 unused, SpriteFrameState *sprite);
void begin_block_action_23_slot_c(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_render_state, ActorRecord *entity);
void update_block_replacement_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_block_floor_trap_slot_c(ActorRecord *body,ObjectPosition *position,SpriteFrameState *sprite,ActorRecord *entity);
void finish_block_action_flag_slot_c(ActorRecord *body,ObjectPosition *position,SpriteFrameState *sprite,ActorRecord *entity);
#endif
