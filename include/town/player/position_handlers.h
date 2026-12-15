#ifndef TOWN_PLAYER_POSITION_HANDLERS_H
#define TOWN_PLAYER_POSITION_HANDLERS_H
#include "town/player/record.h"
struct SpriteFrameState;

/* Position handlers and coordinate queries; private body access views stay opaque. */
struct ObjectPosition;
struct SpriteFrameState;
struct Struct_func_8009BDDC_arg0;
struct TownObjectRecord;

void update_actor_and_select_ground_handler(struct TownPlayerRecord *context, struct ObjectPosition *record, struct SpriteFrameState *action_data);
void update_actor_movement_actions(struct TownPlayerRecord *action, struct ObjectPosition *actor, struct SpriteFrameState *sprite);
void update_ground_countdown_action(struct TownPlayerRecord *state, struct ObjectPosition *object, struct SpriteFrameState *context);
/* Placed copies of update_ground_countdown_action, installed by address. */
void D_80091AF0(struct TownPlayerRecord *state, struct ObjectPosition *object, struct SpriteFrameState *context);
void D_80091F64(struct TownPlayerRecord *state, struct ObjectPosition *object, struct SpriteFrameState *context);
void invoke_handler_when_countdown_expires(struct TownPlayerRecord *state, struct ObjectPosition *update_ctx, struct SpriteFrameState *handler_ctx);
void accelerate_toward_input_keep_speed(struct ObjectPosition *object);
void set_player_y_and_sync_collision(struct ObjectPosition *record, int initial_value);
void set_player_x_and_sync_collision(struct ObjectPosition *record, int initial_value);
void init_player_halfway_move_action(struct TownPlayerRecord *object, struct ObjectPosition *context, struct SpriteFrameState *sprite);
void advance_coordinates_toward_target(struct TownPlayerRecord *state, struct ObjectPosition *position);
void bind_default_data_and_clear_record(struct TownPlayerRecord *object, struct ObjectPosition *forwarded_arg);
void clear_record_and_set_next_handler(struct TownPlayerRecord *object, struct ObjectPosition *setup_arg);
void begin_countdown_initialize_action(struct TownPlayerRecord *object, struct ObjectPosition *preparationValue, struct SpriteFrameState *initializationValue);
void advance_timed_script_controller(struct TownPlayerRecord *record, struct ObjectPosition *call_arg_1, struct SpriteFrameState *call_arg_2, int check_arg);
void tick_countdown_or_advance_cursor(struct TownPlayerRecord *countdown_state, struct ObjectPosition *cursor_state, struct SpriteFrameState *context_value);
int query_lower_bound_with_x_offset(struct ObjectPosition *input_pos);
int get_probe_min_result(struct ObjectPosition *input_pos);
short get_probe_max_result(struct ObjectPosition *input);
void initialize_indexed_object_state(TownPlayerRecord *object, struct ObjectPosition *context, struct SpriteFrameState *sprite);
void interpolate_actor_height_until_timeout(struct TownPlayerRecord *state, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void update_airborne_object_until_ground(struct TownPlayerRecord *context, struct ObjectPosition *object, struct SpriteFrameState *sprite);

extern u8 *player_halfway_move_direction_frames[];

/* set_player_x_and_sync_collision at 0x800966F8. */
void set_global_800_cfcea_initialize_call_callee_800954_c_4(struct ObjectPosition *, s32);

/* set_player_y_and_sync_collision at 0x80096758. */
void set_global_800_cfcec_initialize_call_callee_800954_dc(struct ObjectPosition *, s32);

#endif
