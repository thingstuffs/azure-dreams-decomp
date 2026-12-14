#ifndef DUNGEON_RESOURCE03_SLOT0_H
#define DUNGEON_RESOURCE03_SLOT0_H
#include "engine/node/registration.h"
struct ActorRecord;
#include "dungeon/monster/dragon/display_orientation.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "m2c_compat.h"
#include "shared/def_table.h"
#include "records/Rec_func_801736F4_arg0.h"
#include "records/Rec_func_800AA258_arg2.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status.h"
#include "shared/object_links.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/state.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "sdk/abs.h"
#include "sdk/rand.h"

typedef s32 R03_80170854_M2C_UNK;

s32 generate_random_value(void);

struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
s16 sample_terrain_surface_height();
void select_sprite_entry(void *object_data, s16 table_index, s16 entry_index);

#include "dungeon/item/find_active_rect_containing_point_api.h"
void update_actor_status_and_mp(ActorRecord *entity);
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
s32 check_movement_clearance_and_height(u32, void *, void *, s16);
s32 update_actor_proximity_flag(struct SpriteFrameState *source, ActorRecord *state, s32 lower_limit, s32 upper_limit, s8 *result);
s16 get_actor_height_difference(ActorRecord *left_record, ActorRecord *right_record);
s16 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);
ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
u32 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct S_80047738;
s32 update_actor_movement_to_tile(ActorRecord *move_state, struct ObjectPosition *motion, void *target_tile, ActorRecord *actor);
void spend_actor_mp(ActorRecord *entity, s32 base_reduction);

#include "engine/cd.h"
#include "dungeon/effect/particle.h"

s32 get_entity_effect_value(ActorRecord *entry, s32 effect_id);
s32 func_80042900(ActorRecord *entry, s32 effect_id);
void func_80042B68(ActorRecord *owner, s8 match_type);
s32 get_tile_chebyshev_distance(void *, void *);

s32 interpolate_actor_to_terrain_tile(ActorRecord *move_state, ObjectPosition *motion, SpriteFrameState *target_tile, ActorRecord *height_state);
extern u8 dragon_direction_frames[];
extern u8 dragon_alt_direction_frames[];
extern ActorActionHandler dragon_callbacks[];
extern u8 dragon_frame_set[];
extern u8 dragon_spell_direction_frames[];
extern u8 dragon_reset_frames[];
extern u8 dragon_frame_set_5[];
extern u8 dragon_path_step_direction_frames[];
extern u8 dragon_frame_set_2[];
extern u8 dragon_frame_set_3[];
extern u8 effect_update_tag[];
extern u8 dragon_frame_set_1[];
extern u8 dragon_attack_during_effect_direction_frames[];
extern u8 dragon_attack_effect_direction_frames[];
extern u8 dragon_frame_set_4[];
extern u8 dragon_defeat_direction_frames[];
extern u8 dragon_wake_direction_frames[];
void *spawn_dragon(s16 kind_flags, s16 byte_24, s16 byte_25, s16 value_0a);
void update_dragon_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part);
void dispatch_dragon_actions(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *entity, ActorRecord *actor_state);
void choose_dragon_move(ActorRecord *move_data, ObjectPosition *context, SpriteFrameState *position_data, ActorRecord *actor_data);
#include "dungeon/monster/dragon/transition_effect.h"
s32 relink_dragon_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void finish_dragon_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void complete_dragon_jump_to_destination(struct ActorRecord *jump, ObjectPosition *motion, SpriteFrameState *map_entity, ActorRecord *actor);
void finish_dragon_linked_motion(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void advance_dragon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void cast_dragon_targeted_spell(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor);
void damp_dragon_motion_and_recenter(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *source);
void remove_defeated_dragon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void shrink_hopping_dragon(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void advance_dragon_removal(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_dragon_hop_and_grow(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void wait_dragon_status_and_animate(ActorRecord *in_controller, ObjectPosition *in_context, SpriteFrameState *sprite, ActorRecord *in_actor);
void wait_for_dragon_mp(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
void update_dragon_parent_motion(ActorRecord *actor, ObjectPosition *action, SpriteFrameState *entity, ActorRecord *map_object);
void finish_dragon_thrown_travel(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void finish_dragon_terrain_move(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_dragon_spinning_fall(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_dragon_fade_in(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_dragon_floor_trap(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_dragon_action_flag(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
/* Compatibility for registered relink copies pending LL4 deletion.
 * Production home members use the shared concept directly. */

/* Linked copies of update_dragon_motion_and_facing. */
void update_entity_facing_motion_and_ground(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void func_80152A3C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void update_killer_motion_and_facing_slot_c(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void update_mandara_motion_and_facing(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* dispatch_dragon_actions at 0x8016AE84. */
void ifrit_slot_f_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

#endif
