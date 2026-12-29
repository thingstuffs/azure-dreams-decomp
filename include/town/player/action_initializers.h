#ifndef INCLUDE_TOWN_PLAYER_ACTION_INITIALIZERS_H
#define INCLUDE_TOWN_PLAYER_ACTION_INITIALIZERS_H
struct TownPlayerRecord;
#include "town/player/turn_actions.h"
struct ObjectPosition;
struct SpriteFrameState;

#include "common.h"
#include "shared/town_object.h"

#include "town.h"
void init_actor_action_state(struct TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
s32 init_record_target_approach(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_linked_position_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_ground_input_fallback(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_button_transition_action(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_unchanged_action_fallback(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_target_tile_action(struct TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_flagged_action_fallback(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_input_action_fallback(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_negative_x_step_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_player_jump_countdown(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_countdown_handler_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void start_four_tick_player_wait(struct TownPlayerRecord *player, struct ObjectPosition *motion_context, struct SpriteFrameState *sprite);
void init_positive_x_step_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_twenty_one_tick_diagonal_jump_countdown(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_seven_tick_diagonal_jump_countdown(struct TownPlayerRecord *player, struct ObjectPosition *motion_context, struct SpriteFrameState *sprite);
void start_twenty_one_tick_player_wait(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void start_sixty_tick_player_wait(struct TownPlayerRecord *player, struct ObjectPosition *motion_context, struct SpriteFrameState *sprite);
void init_positive_y_step_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_sixteen_tick_diagonal_jump_countdown(struct TownPlayerRecord *player, struct ObjectPosition *motion_context, struct SpriteFrameState *sprite);
void start_record_action_countdown(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_motion_action_callback(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);


void init_tick_countdown_record(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);

void init_input_angle_random_timer_action(struct TownPlayerRecord *player, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

extern u8 *countdown_handler_direction_frames[2];
extern u8 *linked_position_direction_frames[2];
void init_negative_y_step_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);

#endif
