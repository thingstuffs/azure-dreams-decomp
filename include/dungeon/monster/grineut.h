#ifndef DUNGEON_RESOURCE07_SLOT0_H
#define DUNGEON_RESOURCE07_SLOT0_H
struct ActorRecord;
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "engine/node/registration.h"
#include "dungeon/monster/sprite_callbacks.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/grineut/path_motion.h"
struct ObjectPosition;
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
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
#include "engine/texture.h"


s32 generate_random_value(void);
s16 set_or_clear_actor_status_slot(ActorRecord *owner, s8 id, s8 value);
void initialize_actor_sprite_and_animation(struct ObjectNodeHeader *node, struct ObjectPosition *position, struct SpriteFrameState *sprite, s32 init_flags);

struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
s32 resolve_record_orientation_or_fallback();
#include "dungeon/item/find_active_rect_containing_point_api.h"
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
#include "dungeon/actor/motion.h"
void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
s32 check_movement_clearance_and_height(u32, void *, void *, s16);
s32 update_actor_proximity_flag(struct SpriteFrameState *sprite, ActorRecord *actor, s32 lower_limit, s32 upper_limit, s8 *result);
s16 get_actor_height_difference(ActorRecord *left_actor, ActorRecord *right_actor);
s16 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);
ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct S_80047738;

#include "engine/cd.h"
#include "dungeon/effect/particle.h"

s32 get_entity_effect_value(ActorRecord *actor, s32 effect_id);
s32 func_80042900(ActorRecord *entry, s32 effect_id);
s32 get_tile_chebyshev_distance(void *, void *);

s32 interpolate_actor_to_terrain_tile(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
extern u8 grineut_frame_set_1[];
extern u8 grineut_alt_direction_frames[];
extern ActorActionHandler grineut_callbacks[];
extern u8 grineut_frame_set_3[];
extern u8 grineut_frame_set_4[];
extern u8 grineut_frame_set_2[];
extern u8 grineut_move_direction_frames[];
extern u8 grineut_frame_set_5[];
extern u8 grineut_frame_set_6[];
extern u8 grineut_frame_set[];
extern u8 grineut_attack_direction_frames[];
extern u8 grineut_spell_direction_frames[];
extern u8 grineut_defeat_direction_frames[];
void *spawn_grineut(s16 kind_flags, s16 byte_24, s16 byte_25, s16 value_0a);
void update_grineut_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part);
void dispatch_grineut_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_grineut_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);
void begin_grineut_backstep(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 try_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 relink_grineut_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void move_grineut_to_tile(ActorRecord *body, ObjectPosition *context, SpriteFrameState *source, ActorRecord *actor);
void hop_grineut_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_grineut_linked_motion(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void advance_grineut_attack_step(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void cast_grineut_targeted_spell(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void settle_directional_motion_at_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void remove_defeated_grineut(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void shrink_hopping_grineut(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_grineut_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void grow_hopping_grineut(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_for_grineut_mp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void update_grineut_parent_motion(ActorRecord *body, ObjectPosition *action, SpriteFrameState *entity, ActorRecord *map_object);
void update_thrown_grineut(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void settle_grineut_on_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_spinning_grineut_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void fade_in_grineut(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void resolve_grineut_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void propagate_grineut_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);




void settle_directional_motion_variant(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);


void update_directional_movement_and_center(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);



void decelerate_directional_motion_and_center(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void settle_directional_actor_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void settle_entity_after_directional_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

void *spawn_grineut(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

void grineut_slot_b_action_callback(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 grineut_slot_b_defeat_direction_frames[];
extern u8 grineut_slot_e_defeat_direction_frames[];
extern u8 grineut_slot_e_direction_frames[];
extern u8 grineut_slot_e_sleep_direction_frames[];
void D_80164A28(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

void D_80164E54(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
