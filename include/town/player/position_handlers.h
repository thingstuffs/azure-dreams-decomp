#ifndef TOWN_PLAYER_POSITION_HANDLERS_H
#define TOWN_PLAYER_POSITION_HANDLERS_H
#include "town/player/record.h"
struct SpriteFrameState;

/* Position handlers and coordinate queries; private body access views stay opaque. */
struct ObjectPosition;
struct SpriteFrameState;
struct TownObjectRecord;

void update_actor_and_select_ground_handler(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                            struct SpriteFrameState *sprite);
/* One source stands three times in the town: the wind-up under this name, the attack itself (update_town_attack) and
 * update_player_jump_wind_up. */
void update_timed_ground_action(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite);
void invoke_handler_when_countdown_expires(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite);
void accelerate_toward_input_with_speed_cap(struct ObjectPosition *motion);
void set_player_y_and_sync_collision(struct ObjectPosition *motion, int y);
void set_player_x_and_sync_collision(struct ObjectPosition *motion, int x);
void init_player_halfway_move_action(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite);
void update_raised_player_move_to_target(struct TownPlayerRecord *player, struct ObjectPosition *position);
void stop_player_before_mode_dispatch(struct TownPlayerRecord *player, struct ObjectPosition *position);
void stop_player_before_ground_refresh(struct TownPlayerRecord *player, struct ObjectPosition *position);
void begin_player_wait_then_jump(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);
void dispatch_player_setup_on_script_or_timeout(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                                struct SpriteFrameState *sprite, int unused_arg);
void step_player_x_then_start_y_approach(struct TownPlayerRecord *countdown_state, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite);
int get_probe_min_y_result(struct ObjectPosition *input_pos);
int get_probe_min_result(struct ObjectPosition *input_pos);
short get_probe_max_result(struct ObjectPosition *position);
void release_slot_one_and_wait_four_ticks(TownPlayerRecord *player, struct ObjectPosition *position,
                                          struct SpriteFrameState *sprite);
void interpolate_actor_height_until_timeout(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                            struct SpriteFrameState *sprite);
void update_airborne_object_until_ground(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

extern u8 *player_halfway_move_direction_frames[];

/* Linked copy of set_player_x_and_sync_collision, called with the lower bound. */
void set_player_x_to_lower_bound_and_sync_collision(struct ObjectPosition *, s32);

/* Linked copy of set_player_y_and_sync_collision, called with the lower bound. */
void set_player_y_to_lower_bound_and_sync_collision(struct ObjectPosition *, s32);

#endif
