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
s32 init_record_target_approach(struct TownPlayerRecord *record, struct ObjectPosition *setup_value, struct SpriteFrameState *init_context);
void init_linked_position_action(struct TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *setup_value);
void init_ground_input_fallback(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_button_transition_action(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_unchanged_action_fallback(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_target_tile_action(struct TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_flagged_action_fallback(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_input_action_fallback(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_negative_x_step_action(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_player_countdown_action(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_countdown_handler_action(struct TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_four_tick_record_action(TownObjectRecord *object, s32 motion_context, void *handler_context);
void init_four_tick_target_action(struct TownPlayerRecord *object, struct ObjectPosition *motion_context, struct SpriteFrameState *sprite);
void init_positive_x_step_action(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_twenty_one_tick_record_action(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_seven_tick_record_action(struct TownPlayerRecord *object, struct ObjectPosition *motion_context, struct SpriteFrameState *sprite);
void init_twenty_one_tick_target_action(struct TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_sixty_tick_target_action(struct TownPlayerRecord *object, struct ObjectPosition *motion_context, struct SpriteFrameState *sprite);
void init_positive_y_step_action(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_sixteen_tick_record_action(struct TownPlayerRecord *object, struct ObjectPosition *motion_context, struct SpriteFrameState *sprite);
void init_twenty_one_tick_record_action_b(TownObjectRecord *record, void *unused, void *handler_context);
void start_record_action_countdown(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_motion_action_callback(void *record, struct ObjectPosition *position, void *sprite);

struct EntityRec;

void init_tick_countdown_record(struct TownPlayerRecord *record, struct ObjectPosition *setup_value, struct SpriteFrameState *sprite);

void init_input_angle_random_timer_action(struct TownPlayerRecord *object, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

extern s32 countdown_handler_direction_frames;
extern s32 linked_position_direction_frames;
#endif
