#ifndef MODULE_DUNGEON_OVL_CB3000_H
#define MODULE_DUNGEON_OVL_CB3000_H
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "engine/graphics/select_sprite_entry_api.h"
struct ActorRecord;

#include "shared/dungeon_effect_status.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
struct ObjectPosition;
struct ObjectPosition;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/tile_object.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "records/Rec_D_80082E80.h"
#include "shared/def_table.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/state.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

struct ObjectPosition;
struct SpriteFrameState;

#include "dungeon/monster/block/expand_shrink_effect.h"
#include "dungeon/modules.h"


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




/* Run this action and restore the main state CB_80172944_handler after completion. */



/* Advances a timed actor animation and performs its completion cleanup. */






/* Advance the actor's item action, spawn its effect, and restore its position when finished. */

/* Advance the action wait states, then reset motion and switch scripts. */



/* Delegate this action to its resident implementation. */



/* Delegate this action to its resident implementation. */



/* Delegate this action to its resident implementation. */



/* Run this action and restore the main state CB_80173364_handler when it completes. */



/* Advances the actor_in action state and updates its directional animation. */


/* Updates actor state, directional animation, and the shared transition counter. */





/* Restore the main action handler after movement, or select its fallback animation. */





/* Run this action and restore the main state CB_80173B00_handler after completion. */



/* Run this action and restore the main state CB_80173B64_handler when it completes. */



/* Run this action and restore the main state CB_80173B9C_handler when it completes. */



/* Run this action and restore the main state CB_80173BD4_handler when it completes. */

/* Fade the primitive color and flag the effect when its countdown expires. */

/* Creates an effect at an offset from the source position with randomized rotation. */



/* Projects a quad and adds it to the ordering table when visible. */



/* Render every point in the linked effect chain. */


/* Update an effect's color phases, burst, movement, and remaining lifetime. */





extern void *memcpy(void *, const void *, u32);

/* Create three bands of eight effect segments around the supplied position. */




/* Enter action 23, then release the state CB_80174B3C_handler when the entity action completes. */

/* Processes input, then blends three state channels toward 0x80 and marks completion. */







s32 Control_CD();
















/* Advances the actor transition through turning, color blending, effects, and model replacement. */

/* Resume the action dispatcher after the resident action completes. */

/* Resume the action dispatcher after the resident action completes. */
#include "dungeon/data.h"
extern u8 dungeon_resource_buffer[];
extern u8 block_frame_set_2[];
extern u8 block_slot_g_direction_frames[];
extern u8 block_hurt_direction_frames[8];
extern u8 block_hop_start_direction_frames[8];
extern u8 block_hop_direction_frames[];
extern u8 block_landing_direction_frames[];
extern u8 block_attack_direction_frames[];
extern u8 block_defeat_direction_frames[];
extern u8 block_spell_direction_frames[8];
extern u8 block_frame_set[8];
extern u8 block_frame_set_1[];
extern u8 block_status_frames[];
extern u32 block_image_commands;
extern s16 block_linked_effect_initial_state;
extern s32 block_cd_effect_resource_offsets[];
extern SpritePartTexture block_rotated_effect_sprite_source_template;
extern u8 block_radial_band_sprite_source_template[12];
extern ActorActionHandler block_callbacks[];
extern SpritePartTexture block_item_effect_sprite_source_template;
extern u8 block_image_load_done;
extern u8 block_effect_load_done;
extern void *block_transition_sprite_source;
#include "engine/cd.h"
extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
#include "engine/graphics.h"
extern s32 get_entity_effect_value(ActorRecord *actor, s32 effect_id);
extern s32 func_80042900(ActorRecord *entry, s32 effect_id);
extern void unlink_node(ObjectNodeHeader *node);
extern void select_sprite_entry(void *, s16, s16);
extern s32 lookup_masked_byte_table(ActorRecord *actor);
#include "dungeon/level/unlink_entity_node_api.h"
extern void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
extern void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
extern s16 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);
extern s16 check_movement_clearance_and_height(s16,void *,void *,s32);
extern ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
#include "dungeon/item/find_active_rect_containing_point_api.h"
extern s16 get_tile_chebyshev_distance(void *, void *);
extern s16 get_actor_height_difference(struct ActorRecord *left_actor, struct ActorRecord *right_actor);
#include "dungeon/item.h"
s32 update_actor_proximity_flag(struct SpriteFrameState *sprite, ActorRecord *actor, s32 lower_limit, s32 upper_limit, s8 *result);
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
extern s16 try_claim_dungeon_action_slot(ActorRecord *actor);
#include "dungeon/player/object/action_state.h"

extern s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
extern s32 generate_random_value(); /* Unprototyped: zero or one ignored argument; retail overwrites the first argument. */
struct ObjectNodeHeader;
extern void initialize_actor_sprite_and_animation(struct ObjectNodeHeader *node, struct ObjectPosition *position, struct SpriteFrameState *sprite, s32 init_flags);
#include "dungeon/actor/lifecycle.h"
extern void begin_pushed_actor_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor_in);
extern s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
#include "dungeon/actor/motion.h"

extern s32 interpolate_actor_to_terrain_tile(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);

#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
#include "dungeon/effect.h"
/* Retail banks use the signed-halfword height-query return view; this
 * is the existing certified fa7000 contract, not a per-function flag. */

void initialize_block_sprite_copy(ObjectNodeHeader *object, ActorRecord *owner, ObjectPosition *source_coords);
void *create_linked_object_position(s16 spawn_flags, s16 attr_a, s16 attr_b, s32 attr_c);
void update_block_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite);
void dispatch_actor_turn_and_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_actor_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_and_step_actor_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);
void begin_directional_actor_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *render_state, ActorRecord *entity);
s32 try_begin_adjacent_actor_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_unchecked_directional_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);
s32 resolve_actor_action_readiness(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void finish_actor_step_and_status(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);

void finish_linked_motion_and_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);

void advance_actor_item_action_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
    ActorRecord *actor);
void update_block_value_reaction(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void remove_defeated_block(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void shrink_hopping_block(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void advance_block_removal(ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void resume_actor_after_growth(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);
void wait_actor_status_and_animate(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_actor_mp_and_animate(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity_in);
void update_transformed_actor_and_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_actor_throw_and_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);
void finish_block_terrain_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);
void resume_actor_after_spinning_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);
void resume_actor_after_fade(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_state, ActorRecord *entity);
void fade_timed_primitive_effect(TimedPrimitiveFade *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);
struct RadialBandSegment;
void create_randomized_rotated_effect(struct RadialBandSegment *unused_context, ObjectPosition *source_pos, s32 unused_value, s16 scale);
void project_visible_effect_quad(struct RadialBandSegment *body, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
s32 project_linked_effect_quads(struct RadialBandSegment *segment, ObjectPosition *position, SpriteFrameState *sprite);
void update_radial_effect_band(struct RadialBandSegment *effect, ObjectPosition *position, s32 effect_param);
void create_radial_effect_bands(ActorRecord *owner, struct ObjectPosition *origin, SpriteFrameState *sprite);
void wait_actor_activity_then_complete(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_render_state, ActorRecord *entity);
void finish_sprite_and_restore_tint(MonsterTintTransition *task, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void replace_actor_with_faded_effect(ActorRecord *body, struct ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void resume_actor_after_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void resume_actor_after_action_flag(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

void update_tile_movement_and_height(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void complete_timed_actor_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

#endif
