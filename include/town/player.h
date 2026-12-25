#ifndef TOWN_PLAYER_H
#define TOWN_PLAYER_H
struct SpriteFrameState;
struct SpriteFrameState;
struct TownPlayerRecord;
struct ObjectPosition;

#include "common.h"
#include "shared/sprite_part_command.h"
#include "town/player/interaction_updates.h"
#include "town/player/record.h"


struct TownRectangle;
struct TownObjectRecord;

/* Script command for the player sound effect. */
void invoke_callback_280_c_1(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

/* get_linked_record_field.c */
s32 get_deepest_floor(void);


void tick_player_countdown(struct TownPlayerRecord *player, struct ObjectPosition *position);
void initialize_player_data_reference(struct TownPlayerRecord *player, struct ObjectPosition *position);

/* Phase-specific names of the existing linked-value and flag helpers. */

void set_no_op_scene_handler(struct TownPlayerRecord *out_ptr, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);

#include "town/player/action_object.h"

/* Callback entry points. */
s32 draw_entry_overlays(void);
void *read_and_clear_stored_value(void *unused_0, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite,
                                  struct SpritePartCommand *unused_3, void *unused_4);
void *store_pending_value_and_get_source(void *unused_0, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite,
                                         struct SpritePartCommand *part, void *unused_4);
void dispatch_deferred_callback(s32 callback_first_value, s32 callback_second_value, s32 callback_third_value, s32 unused_value);
void dispatch_state_callback_by_mode(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite, s32 unused);
void forward_player_state_update(TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void forward_state_callback_dispatch(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite, s32 mode);
void no_op_scene_callback_b(void);
/* The deferred player action: installed by the item and interaction states, run with the player body,
 * its position and sprite (dispatch_state_callback_by_mode) or three words (dispatch_deferred_callback). */
extern void (*town_player_action_callback)();
/* An action routine installed in the player body; no C definition yet. */
void update_threshold_object_with_interaction();

/* Functions and data declared for other files. */
#include "shared/entity.h"
/* Adds the gravity step to the position's vertical increment. */
void add_vertical_gravity(struct ObjectPosition *position);

#include "shared/town_object.h"
#include "shared/position_views.h"
struct TownObj;
struct TownVec;
void clamp_x_to_probe_bounds(ObjectPosition *value);
void copy_z_to_collision_motion(ObjectPosition *position);
void copy_x_to_collision_motion(ObjectPosition *value);
void set_height_and_slope_velocity(ObjectPosition *motion, s32 base_value, struct TownVec **vec_ptr);
void correct_fixed_point_value_at_boundaries(ObjectPosition *value);
struct MovingCollider;
s32 get_status_active_entry_matching_direction(struct MovingCollider *entries);
void init_approach_record(struct TownPlayerRecord *player, ObjectPosition *setup_value, struct SpriteFrameState *sprite);
void initialize_scene_action_record(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void begin_town_attack(struct TownPlayerRecord *player, ObjectPosition *unused, struct SpriteFrameState *sprite);
void apply_velocity_friction(ObjectPosition *motion);
void noop_player_scene_action(void);
void sync_collision_motion_xyz(ObjectPosition *position);
s32 select_entry_by_input_direction(struct MovingCollider *collider);
s32 select_adjacent_source_entry(struct TownPlayerRecord *destination, struct MovingCollider *candidates);
void store_input_angle(struct TownPlayerRecord *player);
#include "shared/sprite_frame_state.h"
void initialize_target_and_handler_table(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *unused_sprite);
void tick_countdown_and_initialize_target(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);
void update_airborne_object_with_land_timer(struct TownPlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite);
void update_ground_timed_action(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

#include "shared/dungeon_moving_views.h"
struct IntVector3;
void spawn_radial_objects(struct ObjectPosition *origin, struct IntVector3 *spread, s32 count);


void accelerate_toward_input_angle(ObjectPosition *position);

s16 evaluate_primary_probe_samples(struct IntVector3 *position, s32 index);
void clamp_x_then_correct_boundaries(ObjectPosition *position);
void correct_boundaries_then_clamp_x(ObjectPosition *position);
void begin_town_actor_interaction(struct TownPlayerRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
void play_periodic_sound(s32 count, s32 interval);

void clear_action_globals(void);
s32 push_point_to_containing_edges(s32 *x, s32 *y);

s32 sum_enabled_record_weights(void);

void apply_global_scene_value(u8 **entries);
void initialize_town_context_action(void);

s32 step_angle_toward(s32 angle_delta, s32 target_angle, s32 step);

void apply_pending_indexed_value(s32 index, SpritePartCallback callback);
void apply_pending_table_entry(s32 index, SpritePartCallback callback);

#include "shared/vector.h"
#include "town/player/record.h"
void apply_actor_control_offsets(ObjectPosition *position);
void copy_scene_payload_position(void *output);
void dispatch_parameterized_or_default(struct TownRectangle **entries);
u32 view_relative_angle_sector(s32 angle);


void begin_countdown_advance_cursor_action(struct TownPlayerRecord *player, ObjectPosition *setup_parameter, struct SpriteFrameState *sprite);

s32 record_value_table_contains(s32 target_value);
void complete_player_action(TownPlayerRecord *actor_arg, ObjectPosition *motionState, struct SpriteFrameState *sprite);


void step_x_toward_fixed_target(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void run_player_indexed_handler(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void set_player_travel_timing(struct TownPlayerRecord *actor, ObjectPosition *motion, struct SpriteFrameState *sprite);

void tick_countdown_and_reset_value(TownPlayerRecord *player, ObjectPosition *value, struct SpriteFrameState *sprite);

void update_falling_actor_and_handle_ground(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);
/* A placed copy of update_falling_actor_and_handle_ground, installed by address. */

void initialize_record_with_update_parameters(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void dispatch_actor_interaction_actions(struct TownPlayerRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite);


void update_actor_interaction_actions(struct TownPlayerRecord *self_arg, ObjectPosition *position, SpriteFrameState *sprite);

void run_action_with_idle_fallback(struct TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite);


void update_countdown_and_fallback(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void dispatch_fallback_request(struct TownPlayerRecord *request, ObjectPosition *position, SpriteFrameState *sprite, s32 check_param);
void invoke_object_state_callback(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);

void initialize_record_and_select_active_data(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);
void initialize_shared_scene_data(struct TownPlayerRecord *out_ptr, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void accelerate_toward_angle_capped(s16 angle, s32 max_length, ObjectPosition *vector);
void update_ground_countdown_unless_busy(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

extern struct RECT player_overlay_draw_rect;
/* The collider face tested for each eighth of the facing angle; the diagonals hold -1. */
extern s32 facing_collider_faces[8]; /* the collider face in front of the player for each eighth of a turn, -1 on a diagonal */
extern s32 D_80110EC0;

extern u8 player_block_value_script[];
extern s32 player_target_y_bases[3];

void reset_action_handler_on_flag(struct TownPlayerRecord *handler_slot, ObjectPosition *position, struct SpriteFrameState *sprite);

void rebuild_menu_node_list(TownPlayerRecord *owner, ObjectPosition *position, struct SpriteFrameState *sprite);

void spawn_directional_effects(ObjectPosition *origin, s32 effect_count);

/* evaluate_primary_probe_samples at 0x80095BF0, 0x80095C20, 0x80095C50. */
s16 evaluate_probe_adjustment_samples(struct IntVector3 *, s32);
s16 evaluate_secondary_probe_samples(struct IntVector3 *, s32);
s16 evaluate_position_entry_samples(struct IntVector3 *, s32);

void update_actor_movement_actions(struct TownPlayerRecord *action, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void set_flagged_entry_values(SpritePartCommand **recordLists, SpritePartCallback callback);

#endif
