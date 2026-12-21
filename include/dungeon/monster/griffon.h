#ifndef DUNGEON_RESOURCE08_SLOT0_H
#define DUNGEON_RESOURCE08_SLOT0_H
struct ActorRecord;

#include "shared/dungeon_effect_status.h"
#include "dungeon/monster/sprite_callbacks.h"
#include "dungeon/monster/action_entries.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
#include "engine/graphics/select_sprite_entry_api.h"
struct ObjectPosition;
struct ObjectPosition;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "shared/def_table.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
#include "sdk/abs.h"
struct SpriteFrameState;
struct ObjectPosition;





/* Lifetime stored in the body of the positioned black sprite effect. */
typedef struct PositionedSpriteEffectBody {
    /* PAD: Bytes 0x00-0x19 keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x1A];
    s16 ticks_remaining;
} PositionedSpriteEffectBody;



extern s32 Control_CD();
s32 generate_random_value(void);
s16 set_or_clear_actor_status_slot(ActorRecord *owner, s8 id, s8 value);
void initialize_actor_sprite_and_animation(struct ObjectNodeHeader *node, struct ObjectPosition *position, struct SpriteFrameState *sprite, s32 init_flags);
#include "dungeon/actor/lifecycle.h"
s16 sample_terrain_surface_height();
s32 resolve_record_orientation_or_fallback();
#include "dungeon/item/find_active_rect_containing_point_api.h"
void update_actor_status_and_mp(ActorRecord *entity);
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
void begin_actor_move_to_target_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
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
struct ObjectNodeHeader;
s32 update_actor_movement_to_tile(ActorRecord *move_state, struct ObjectPosition *motion, void *target_tile, ActorRecord *actor);
void spend_actor_mp(ActorRecord *entity, s32 base_reduction);

#include "engine/cd.h"
#include "dungeon/effect/particle.h"
s32 update_actor_hop_and_shrink(struct ActorRecord *animation, struct ObjectPosition *motion, SpriteFrameState *scale, struct ActorRecord *render);

s32 get_entity_effect_value(ActorRecord *entry, s32 effect_id);
s32 func_80042900(ActorRecord *entry, s32 effect_id);
s32 get_tile_chebyshev_distance(void *, void *);

s32 update_actor_transform_from_parent(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
s32 interpolate_actor_to_terrain_tile(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
void project_sprite_commands(void *context, struct ObjectPosition *position, struct SpriteFrameState *entry, s16 depth_bias);
void unlink_node(ObjectNodeHeader *);
void sound_set_cd_cue_parameters(int value_0, int value_1, int value_2, int value_3);
#include "engine/graphics.h"
s32 lookup_masked_byte_table(ActorRecord *actor);
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/item.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
extern u8 griffon_direction_frames[];
extern u8 griffon_frame_set_3[];
extern ActorActionHandler griffon_behavior_handlers[];
extern u8 griffon_frame_set_4[];
extern u8 griffon_frame_set_6[];
extern u8 griffon_frame_set_1[];
extern u8 griffon_move_direction_frames[];
extern u8 griffon_step_direction_frames[];
extern u8 griffon_hop_direction_frames[];
extern u8 griffon_frame_set[];
extern u8 griffon_frame_set_5[];
extern u8 griffon_frame_set_2[];
extern u8 griffon_frame_set_14[];
extern u8 griffon_frame_set_13[];
extern s16 griffon_sprite_vertex_y_offset[];
extern u8 griffon_tinted_sprite_commands[];
extern void *griffon_transition_sprite_source[];
extern u8 resource_completion_callback_address[];
extern u8 dungeon_resource_buffer[];
extern u32 griffon_image_commands[];
extern s32 griffon_cd_effect_resource_offsets[];
extern u8 griffon_image_load_done[];
extern u8 griffon_effect_load_done[];
void *spawn_griffon_slot_g(s16 kind_flags, s16 tile_x, s16 tile_y, s16 part_id);
void update_griffon_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite);
void update_griffon_actor_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *object, ActorRecord *actor_data);
void advance_griffon_stored_path(ActorRecord *action, ObjectPosition *action_id, SpriteFrameState *entity, ActorRecord *move_state);
void begin_griffon_step_animation(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *display, ActorRecord *orientation);
s32 try_griffon_attack(ActorRecord *action_state, ObjectPosition *motion_param, SpriteFrameState *sprite, ActorRecord *actor);
void begin_griffon_attack(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor);
s32 relink_griffon_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void finish_griffon_tile_move(ActorRecord *state, ObjectPosition *context, SpriteFrameState *source, ActorRecord *target);
void hop_griffon_to_tile(ActorRecord *action, ObjectPosition *motion,SpriteFrameState *sprite, ActorRecord *actor);
void finish_griffon_linked_motion(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void advance_griffon_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_item_activation_and_cleanup(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *object);
void advance_action_phase_and_process_actor(ActorRecord *action, struct ObjectPosition *motion,struct SpriteFrameState *sprite, ActorRecord *entity);
void remove_defeated_griffon(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void shrink_hopping_griffon(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void advance_griffon_removal(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_griffon_hop_and_grow(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void update_sleeping_griffon(ActorRecord *controller, ObjectPosition *actor_index, SpriteFrameState *sprite, ActorRecord *actor);
void wait_for_griffon_mp(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
void update_griffon_parent_motion(ActorRecord *actor, ObjectPosition *action, SpriteFrameState *entity, ActorRecord *map_object);
void finish_griffon_thrown_travel(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void finish_griffon_terrain_settle(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_griffon_spinning_fall(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_griffon_fade_in(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
s32 project_griffon_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *entry_data, SpriteFrameState *entry, s32 unused);
void spin_and_grow_sprite(u16 *record_data, ObjectPosition *unused_position, SpriteFrameState *object);
void create_tinted_rotated_sprite(PositionedSpriteEffectBody *unused_0, ObjectPosition *source_pos, SpriteFrameState *unused_sprite, s8 green, u8 red_blue);
void expand_tinted_sprite_and_expire(PositionedSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void create_black_sprite_effect(ActorRecord *unused, ObjectPosition *source_pos, SpriteFrameState *unused_context);
void wait_for_griffon_action_slot(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *other_data);
void finish_griffon_effect_and_tint(MonsterTintTransition *task, ObjectPosition *context, SpriteFrameState *input);
void advance_griffon_replacement(ActorRecord *effect_state, ObjectPosition *position, SpriteFrameState *entity, ActorRecord *actor);
void finish_griffon_floor_trap(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_griffon_action_flag(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void *spawn_griffon_actor(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);


void advance_entity_movement_and_settle_tile(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void update_actor_directional_movement(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void update_directional_motion_and_center_variant(ActorRecord *controller, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);


void update_directional_motion(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void update_griffon_recoil(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

void D_8014CA50(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

extern u8 griffon_slot_a_defeat_direction_frames[];
void griffon_slot_b_action_callback(ActorRecord *body, ObjectPosition *position,
                                    struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 griffon_slot_b_defeat_direction_frames[];
extern u8 griffon_slot_d_defeat_direction_frames[];
extern u8 griffon_slot_f_defeat_direction_frames[];
extern u8 griffon_slot_a_direction_frames[];
extern u8 griffon_slot_a_sleep_direction_frames[];
extern u8 griffon_slot_d_direction_frames[];
extern u8 griffon_slot_d_sleep_direction_frames[];
extern u8 griffon_slot_f_action_callback;
extern u8 griffon_slot_f_direction_frames[];
extern u8 griffon_slot_f_sleep_direction_frames[];

void D_8015EA50(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void D_8016AA50(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

#endif
