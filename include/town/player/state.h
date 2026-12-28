#ifndef TOWN_PLAYER_STATE_H
#define TOWN_PLAYER_STATE_H

struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/player/state/. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/position_views.h"
#include "town/player/record.h"
#include "town/player/state_fields.h"

struct TownRectangle;
struct TownObjectRecord;

/* advance_player_state.c */
void advance_rise_to_apex(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

/* clear_script_flag_bit.c */
void clear_script_flag_bit(s32 bit_index);

/* clear_shared_flag_and_initialize_object.c */
void clear_action_byte_and_launch_player(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* sync_collision_motion_y.c */
void sync_collision_motion_y(ObjectPosition *position);

/* play_sound_by_height_range.c */
void play_sound_by_height_range(void);

/* ease_object_value_and_advance_state.c */
void raise_player_then_move_to_target(TownPlayerRecord *player, ObjectPosition *position);

/* forward_state_value_to_handler_a.c */
void forward_state_value_to_handler_a(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

/* forward_state_value_to_handler_b.c */
void forward_state_value_to_handler_b(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

/* get_script_flag_mask.c */
s32 get_script_flag_mask(s32 flagIndex);

/* initialize_action_object_type_three.c */
void install_actor_interaction_handler(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* initialize_mode_state_tables.c */
void init_default_town_motion_bounds(void);

/* initialize_player_slot_state.c */
void face_player_zero_in_own_frames(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_record_and_clear_shared_flag.c */
void start_sixteen_tick_player_wait(struct TownPlayerRecord *primary_value, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_state_from_terminated_entries.c */
void init_place_motion_bounds(struct TownRectangle **entries);

/* read_script_flag_range.c */
s32 read_script_flag_range(s32 start_index, s32 count);

/* reset_player_slot_state.c */
void start_timed_player_move_to_target(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* run_the_action_sequence_context_unless_flag_a_set.c */
struct ObjectNodeHeader;
struct ObjectNodeHeader *create_item_menu_unless_minigame(struct ObjectNodeHeader **list_head);

/* select_next_item_state.c */
void start_item_pickup_unless_bag_full(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

/* set_handler_counter_and_clear_flag.c */
void init_twelve_tick_diagonal_jump_countdown(struct TownPlayerRecord *player, ObjectPosition *position);

/* set_script_flag_bit.c */
void set_script_flag_bit(s32 bit_index);

/* set_state_bytes_from_flags.c */
void set_collider_flags_from_hit_sides(s32 flags, struct TownObjectRecord *object);

/* stop_scene_player_and_defer_action_setup.c */
void stop_scene_player_and_defer_action_setup(void);

/* update_town_leap_attack.c */
void update_town_leap_attack(struct TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite);

/* update_actor_and_dispatch_state.c */
void steer_player_jump_to_apex(TownPlayerRecord *actor, ObjectPosition *motion, struct SpriteFrameState *sprite);

/* update_actor_with_interaction_state.c */
void update_actor_with_interaction_state(struct TownPlayerRecord *controller, ObjectPosition *position, SpriteFrameState *sprite);

/* update_entity_and_dispatch_timed_state.c */
void slow_player_then_open_pending_item_menu(struct TownPlayerRecord *state, ObjectPosition *position, struct SpriteFrameState *sprite);

/* write_script_flag_range.c */
void write_script_flag_range(s32 base, s32 bits, s32 count);

void update_player_interactions_until_anim_done(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);



extern u8 town_item_menu_bag_full_message[];

void adjust_blocking_rect_x_edges_by_y(ObjectPosition *position);

/* get_script_flag_mask at 0x8001E670. */
s32 func_8001E670(s32 flag_index);

/* Linked copy of set_script_flag_bit. */
void func_8001849C(s32);

#endif
