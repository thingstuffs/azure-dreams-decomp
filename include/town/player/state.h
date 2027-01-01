#ifndef TOWN_PLAYER_STATE_H
#define TOWN_PLAYER_STATE_H

struct SpriteFrameState;
/* Player action handlers, collision helpers and script flag accessors. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/position_views.h"
#include "town/player/record.h"
#include "town/player/state_fields.h"

struct TownRectangle;
struct TownObjectRecord;

/* advance_rise_to_apex.c */
void update_rise_to_apex(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

/* clear_script_flag_bit.c */
void clear_script_flag_bit(s32 bit_index);

/* clear_action_byte_and_launch_player.c */
void clear_action_byte_and_launch_player(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

/* sync_collision_motion_y.c */
void sync_collision_motion_y(ObjectPosition *position);

/* play_sound_by_height_range.c */
void play_sound_by_height_range(void);

/* raise_player_then_move_to_target.c */
void raise_player_then_move_to_target(TownPlayerRecord *player, ObjectPosition *position);

/* forward_state_value_to_handler_a.c */
void forward_state_value_to_handler_a(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

/* forward_state_value_to_handler_b.c */
void forward_state_value_to_handler_b(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

/* get_script_flag_mask.c */
s32 get_script_flag_mask(s32 flagIndex);

/* initialize_action_object_type_three.c */
void install_actor_interaction_handler(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                       struct SpriteFrameState *unused_sprite);

/* motion_bounds.c */
void init_default_town_motion_bounds(void);

/* face_player_zero_in_own_frames.c */
void face_player_zero_in_own_frames(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite);

/* start_sixteen_tick_player_wait.c */
void start_sixteen_tick_player_wait(struct TownPlayerRecord *player, ObjectPosition *position,
                                    struct SpriteFrameState *sprite);

/* motion_bounds.c */
void init_place_motion_bounds(struct TownRectangle **entries);

/* read_script_flag_range.c */
s32 read_script_flag_range(s32 start_index, s32 count);

/* start_timed_player_move_to_target.c */
void start_timed_player_move_to_target(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                       struct SpriteFrameState *sprite);

/* create_item_menu_unless_minigame.c */
struct ObjectNodeHeader;
struct ObjectNodeHeader *create_item_menu_unless_minigame(struct ObjectNodeHeader **list_head);

/* start_item_pickup_unless_bag_full.c */
void start_item_pickup_unless_bag_full(struct TownPlayerRecord *player, ObjectPosition *position,
                                       SpriteFrameState *sprite);

/* init_twelve_tick_diagonal_jump_countdown.c */
void init_twelve_tick_diagonal_jump_countdown(struct TownPlayerRecord *player, ObjectPosition *position);

/* set_script_flag_bit.c */
void set_script_flag_bit(s32 bit_index);

/* Bits identify the moving box's face, including when pushed out of a blocking rectangle. */
enum TownHitSide { TOWN_HIT_NONE = 0, TOWN_HIT_MAX_X = 0x1, TOWN_HIT_MIN_X = 0x10, TOWN_HIT_MAX_Y = 0x100, TOWN_HIT_MIN_Y = 0x1000 };

/* set_collider_flags_from_hit_sides.c */
void set_collider_flags_from_hit_sides(s32 flags, struct TownObjectRecord *object);

/* stop_scene_player_and_defer_action_setup.c */
void stop_scene_player_and_defer_action_setup(void);

/* update_town_leap_attack.c */
void update_town_leap_attack(struct TownPlayerRecord *player, ObjectPosition *position,
                             struct SpriteFrameState *sprite);

/* steer_player_jump_to_apex.c */
void steer_player_jump_to_apex(TownPlayerRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite);

/* update_actor_with_interaction_state.c */
void update_actor_with_interaction_state(struct TownPlayerRecord *player, ObjectPosition *position,
                                         SpriteFrameState *sprite);

/* slow_player_then_open_pending_item_menu.c */
void slow_player_then_open_pending_item_menu(struct TownPlayerRecord *player, ObjectPosition *position,
                                             struct SpriteFrameState *sprite);

/* write_script_flag_range.c */
void write_script_flag_range(s32 base, s32 bits, s32 count);

void update_player_interactions_until_anim_done(struct TownPlayerRecord *player, ObjectPosition *position,
                                                SpriteFrameState *sprite);

extern u8 town_item_menu_bag_full_message[];

void adjust_blocking_rect_x_edges_by_y(ObjectPosition *position);

/* Linked copy of set_script_flag_bit. */
void func_8001849C(s32);

#endif
