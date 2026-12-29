#ifndef TOWN_PLAYER_OBJECT_H
#define TOWN_PLAYER_OBJECT_H
#include "town/player/record.h"
struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/player/object/. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/position_views.h"

struct TownObject;

/* start_ground_motion_adjust.c */
void start_ground_motion_adjust(struct TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *unused_sprite);

/* clear_object_velocity.c */
void clear_object_velocity(ObjectPosition *motion);

/* retire_object_on_check_or_call_handler.c */
void retire_object_on_check_or_call_handler(struct TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

#include "town/player/action_object.h"

/* initialize_entry_object_and_play_sound.c */
void start_player_directional_step_with_sound(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_global_player_object.c */
void initialize_global_player_object(void);

/* initialize_indexed_object_and_clear_flags.c */
void stop_player_reset_frames_and_clear_slot_one(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_indexed_object_and_lookup_value.c */
void face_player_toward_target(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_object_and_reset_value.c */
void stop_player_and_schedule_quarter_turn(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_object_and_run_follow_up.c */
void begin_player_follow_up_action(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_object_transform_and_handler.c */
void launch_player_with_fixed_velocity(struct TownPlayerRecord *player, ObjectPosition *transform, struct SpriteFrameState *sprite);

/* initialize_player_entity_callbacks.c */
void start_player_walk_to_offset_point(s32 facing, s32 x, s32 y);

/* initialize_player_object.c */
void initialize_player_object(struct TownPlayerRecord *player);

/* initialize_player_object_data.c */
void stop_player_and_return_to_standing(void);

/* initialize_scaled_effect_object.c */
void initialize_scaled_effect_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_unit_scale_object.c */
void init_bookshelf_fall_effect_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* reset_indexed_object_and_process_context.c */
void start_player_six_tick_pick_up(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* reset_indexed_object_and_set_handler.c */
void start_player_move_to_target_height(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* retire_object_on_check_or_callback.c */
void retire_object_on_check_or_callback(TownObjectRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite);

/* tick_countdown_and_initialize_object.c */
void tick_countdown_and_initialize_object(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* update_airborne_object_with_land_effects.c */
void update_airborne_object_with_land_effects(struct TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite);

/* Shared player movement, interaction and item menu callbacks and frame data. */
#include "shared/sprite_frame_state.h"

void step_actor_minus_y_for_timer(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

void start_player_run_with_random_timer(struct TownPlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite);

void update_standing_player_and_item_menu(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

void update_player_interactions_and_item_menu(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

/* Player sub-callback installed on landing when the next upward motion starts. */
void adjust_object_motion_at_threshold(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void damp_velocity_toward_input_limits(ObjectPosition *motion);

extern u8 **town_player_direction_frame_sets[];

struct ObjectPosition;

/* Linked copy of tick_countdown_and_initialize_object. */
void tick_countdown_and_initialize_record(struct TownPlayerRecord *, struct ObjectPosition *, struct SpriteFrameState *);

#endif
