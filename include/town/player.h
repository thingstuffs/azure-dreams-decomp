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

/* Ask the town sound service to fade out the music sequence. */
void start_town_sequence_fade(void);

/* get_deepest_floor.c */
s32 get_deepest_floor(void);

void launch_player_after_countdown(struct TownPlayerRecord *player, struct ObjectPosition *position);
void begin_player_upward_motion(struct TownPlayerRecord *player, struct ObjectPosition *position);

void set_noop_player_action(struct TownPlayerRecord *out_ptr, struct ObjectPosition *unused_position,
                            struct SpriteFrameState *sprite);

#include "town/player/action_object.h"

/* Callback entry points. */
s32 draw_player_with_terrain_overlay(struct TownPlayerRecord *unused_player, struct ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite);
void *take_pending_sprite_command(void);
void *save_sprite_command_and_jump_to_reference_sprite(void *unused_0, struct ObjectPosition *unused_position,
                                                       struct SpriteFrameState *unused_sprite,
                                                       struct SpritePartCommand *part);
void dispatch_deferred_callback(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite, s32 unused_value);
void dispatch_state_callback_by_mode(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite, s32 unused);
void forward_player_state_update(TownPlayerRecord *player, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);
void forward_state_callback_dispatch(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite, s32 unused);
void noop_player_action(void);
/* The deferred player action: installed by the item and interaction states, run with the player body,
 * its position and sprite (dispatch_state_callback_by_mode, dispatch_deferred_callback). */
extern void (*town_player_action_callback)(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite);

/* Shared player movement, collision and action routines and data. */
#include "shared/entity.h"
/* Adds the gravity step to the position's vertical increment. */
void add_vertical_gravity(struct ObjectPosition *position);

#include "shared/town_object.h"
#include "shared/position_views.h"
struct SVECTOR;
void clamp_x_to_probe_bounds(ObjectPosition *position);
void copy_z_to_collision_motion(ObjectPosition *position);
void copy_x_to_collision_motion(ObjectPosition *position);
void set_height_and_slope_velocity(ObjectPosition *motion, s32 ground_height, struct SVECTOR **slope_vector);
void clamp_y_to_probe_bounds(ObjectPosition *position);
struct MovingCollider;
s32 get_status_active_entry_matching_direction(struct MovingCollider *entries);
void init_approach_record(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);
void start_player_standing(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                           struct SpriteFrameState *sprite);
void begin_town_attack(struct TownPlayerRecord *player, ObjectPosition *unused_position,
                       struct SpriteFrameState *sprite);
void apply_velocity_friction(ObjectPosition *motion);
void noop_player_scene_action(void);
void sync_collision_motion_xyz(ObjectPosition *position);
s32 select_entry_by_input_direction(struct MovingCollider *collider);
s32 select_adjacent_source_entry(struct TownPlayerRecord *destination, struct MovingCollider *candidates);
void store_input_angle(struct TownPlayerRecord *player);
#include "shared/sprite_frame_state.h"
void stop_player_and_schedule_mode_dispatch(struct TownPlayerRecord *player, ObjectPosition *position,
                                            SpriteFrameState *unused_sprite);
void resume_player_dispatch_on_timeout(struct TownPlayerRecord *player, ObjectPosition *position,
                                       SpriteFrameState *sprite);
void update_player_fall_until_landing(struct TownPlayerRecord *player, ObjectPosition *position,
                                      SpriteFrameState *sprite);
void update_ground_timed_action(struct TownPlayerRecord *player, ObjectPosition *position,
                                struct SpriteFrameState *sprite);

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

s32 sum_enabled_building_weights(void);

void set_player_direction_frames(u8 **entries);
void return_town_player_to_standing(void);

s32 step_angle_toward(s32 angle_or_delta, s32 target_angle, s32 step);

void set_player_sprite_group_callback(s32 index, SpritePartCallback callback);
void set_town_sprite_group_callback(s32 index, SpritePartCallback callback);

#include "shared/vector.h"
#include "town/player/record.h"
void apply_actor_control_offsets(ObjectPosition *position);
void copy_scene_payload_position(void *output);
void init_player_motion_bounds(struct TownRectangle **entries);
u32 view_relative_angle_sector(s32 angle);

void start_timed_player_walk_along_x(struct TownPlayerRecord *player, ObjectPosition *position,
                                     struct SpriteFrameState *sprite);

s32 has_pending_building(s32 building_id);
void complete_player_action(TownPlayerRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite);

void step_x_toward_fixed_target(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void reset_player_motion_and_stand(struct TownPlayerRecord *player, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);

void set_player_travel_timing(struct TownPlayerRecord *actor, ObjectPosition *position,
                              struct SpriteFrameState *sprite);

void face_player_quarter_turn_on_timeout(TownPlayerRecord *player, ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

void update_falling_actor_and_handle_ground(TownPlayerRecord *player, ObjectPosition *position,
                                            struct SpriteFrameState *sprite);

void start_player_travel_to_target(struct TownPlayerRecord *player, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);

void dispatch_actor_interaction_actions(struct TownPlayerRecord *actor, ObjectPosition *position,
                                        struct SpriteFrameState *sprite);

void update_actor_interaction_actions(struct TownPlayerRecord *self_arg, ObjectPosition *position,
                                      SpriteFrameState *sprite);

void run_action_with_idle_fallback(struct TownPlayerRecord *player, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);

void handle_interactions_until_idle_timeout(struct TownPlayerRecord *player, ObjectPosition *position,
                                            struct SpriteFrameState *sprite);

void dispatch_fallback_request(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);
void invoke_object_state_callback(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                  struct SpriteFrameState *sprite);

void save_player_pose_and_schedule_mode_dispatch(struct TownPlayerRecord *player, ObjectPosition *position,
                                                 SpriteFrameState *sprite);
void suspend_player_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite);
void accelerate_toward_angle_capped(s16 angle, s32 max_length, ObjectPosition *vector);
void update_player_slide_until_actions_resume(struct TownPlayerRecord *player, ObjectPosition *position,
                                              struct SpriteFrameState *sprite);

extern struct RECT player_overlay_draw_rect;
/* The collider face tested for each eighth of the facing angle; the diagonals hold -1. */
extern s32 facing_collider_faces[8];

extern u8 player_block_value_script[];
extern s32 player_target_y_offsets[3];

void update_player_periodic_effect_and_check_anim_done(struct TownPlayerRecord *player, ObjectPosition *position,
                                                       struct SpriteFrameState *sprite);

void update_town_player(TownPlayerRecord *owner, ObjectPosition *position, struct SpriteFrameState *sprite);

void spawn_directional_effects(ObjectPosition *origin, s32 effect_count);

/* Further collision probes, used by resolve_collision_axis_order. */
s16 evaluate_probe_adjustment_samples(struct IntVector3 *, s32);
s16 evaluate_secondary_probe_samples(struct IntVector3 *, s32);
s16 evaluate_position_entry_samples(struct IntVector3 *, s32);

void update_actor_movement_actions(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite);
void set_flagged_entry_values(SpritePartCommand **recordLists, SpritePartCallback callback);

/* select_adjacent_source_entry returns the carry or pickup action for Cross. */
enum AdjacentResult {
    ADJACENT_NONE = 0, /* Clear the carried object when no eligible contact is found */
    ADJACENT_PICKUP = 1, /* Select a facing object that can be picked up */
    ADJACENT_OVERHEAD = 2, /* Carry the object already touching the top of the player */
};

/* select_entry_by_input_direction and its status query return the kind of contact ahead. */
enum DirectionEntryResult {
    DIRECTION_ENTRY_SCRIPT = -1, /* The contact has mode 1 and can run its object script */
    DIRECTION_ENTRY_NONE = 0, /* No contact matches the input direction */
    DIRECTION_ENTRY_MOVE = 1, /* A matching contact of another mode allows the movement action */
};

/* set_player_sprite_group_callback installs an attachment callback in a player animation group. */
enum TownAnimGroup {
    TOWN_ANIM_GROUP_COURSE = 0xE4, /* Attach pending sprite commands to the player in the course minigame */
    TOWN_ANIM_GROUP_BICYCLE = 0xE5, /* Attach pending bicycle commands to the rider’s sprite */
};

#endif
