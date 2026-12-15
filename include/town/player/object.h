#ifndef TOWN_PLAYER_OBJECT_H
#define TOWN_PLAYER_OBJECT_H
#include "town/player/record.h"
struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/player/object/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/position_views.h"

struct S_func_800A6C4C_0;
struct TownObject;

/* The callback slot at +0x04 of the state initialized by the binder. */

/* start_ground_motion_adjust.c */
void start_ground_motion_adjust(struct TownPlayerRecord *state, ObjectPosition *record, struct SpriteFrameState *unused_action_data);

/* clear_object_velocity.c */
void clear_object_velocity(ObjectPosition *record);

/* retire_object_on_check_or_call_handler.c */
void retire_object_on_check_or_call_handler(struct S_func_800A6C4C_0 *object, ObjectPosition *position, s32 callback_data);

/* initialize_action_object_and_play_sound.c */
void initialize_action_object_and_play_sound(struct TownPlayerRecord *record, ObjectPosition *unused, struct SpriteFrameState *sprite);

/* initialize_entry_object_and_play_sound.c */
void initialize_entry_object_and_play_sound(TownPlayerRecord *object, ObjectPosition *table_target, struct SpriteFrameState *sprite);

/* initialize_global_player_object.c */
void initialize_global_player_object(void);

/* initialize_indexed_object_and_clear_flags.c */
void initialize_indexed_object_and_clear_flags(struct TownPlayerRecord *object, ObjectPosition *setupValue, struct SpriteFrameState *initializationValue);

/* initialize_indexed_object_and_lookup_value.c */
void initialize_indexed_object_and_lookup_value(TownPlayerRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_object_and_reset_value.c */
void initialize_object_and_reset_value(struct TownPlayerRecord *object, ObjectPosition *setupArgument, struct SpriteFrameState *sprite);

/* initialize_object_and_run_follow_up.c */
void initialize_object_and_run_follow_up(struct TownPlayerRecord *object, ObjectPosition *followUpArg, struct SpriteFrameState *sprite);

/* initialize_object_transform_and_handler.c */
void initialize_object_transform_and_handler(struct TownPlayerRecord *object, ObjectPosition *transform, struct SpriteFrameState *sprite);

/* initialize_player_entity_callbacks.c */
void initialize_player_entity_callbacks(s32 entity_id, s32 x, s32 y);

/* initialize_player_object.c */
void initialize_player_object(struct TownPlayerRecord *object);

/* initialize_player_object_data.c */
void initialize_player_object_data(void);

/* initialize_randomized_object_action.c */

/* initialize_scaled_effect_object.c */
void initialize_scaled_effect_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *transform);

/* initialize_unit_scale_object.c */
void initialize_unit_scale_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *transform);

/* reset_indexed_object_and_process_context.c */
void reset_indexed_object_and_process_context(struct TownPlayerRecord *object, ObjectPosition *context, struct SpriteFrameState *sprite);

/* reset_indexed_object_and_set_handler.c */
void reset_indexed_object_and_set_handler(struct TownPlayerRecord *object, ObjectPosition *context, struct SpriteFrameState *sprite);

/* retire_object_on_check_or_callback.c */
void retire_object_on_check_or_callback(TownObjectRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite);

/* tick_countdown_and_initialize_object.c */
void tick_countdown_and_initialize_object(struct TownPlayerRecord *state, ObjectPosition *context, struct SpriteFrameState *sprite);
/* Placed copies of tick_countdown_and_initialize_object, installed by address. */
void record_action_update_address(struct TownPlayerRecord *state, ObjectPosition *context, s32 mode);
void D_80098104(struct TownPlayerRecord *state, ObjectPosition *context, s32 mode);

/* update_entity_and_handle_flagged_action.c */

/* update_entity_countdown_transition.c */

/* update_object_and_countdown.c */

/* update_airborne_object_with_land_effects.c */
void update_airborne_object_with_land_effects(struct TownPlayerRecord *player, ObjectPosition *object, struct SpriteFrameState *update_arg);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
#include "shared/sprite_frame_state.h"

void update_object_and_countdown(struct TownPlayerRecord *state, ObjectPosition *object, SpriteFrameState *sprite);

void initialize_randomized_object_action(struct TownPlayerRecord *object, ObjectPosition *motion, SpriteFrameState *sprite);

void update_entity_and_handle_flagged_action(struct TownPlayerRecord *record_arg, ObjectPosition *position, SpriteFrameState *sprite);

void update_entity_countdown_transition(struct TownPlayerRecord *record_arg, ObjectPosition *position, SpriteFrameState *sprite);

/* Retail motion-handler callback address used by the object binder. */
void adjust_object_motion_at_threshold(s32 context, ObjectPosition *record, s32 action_data);

void damp_velocity_toward_input_limits(ObjectPosition *object);

extern u8 **town_player_handler_entries[];

struct ObjectPosition;

/* tick_countdown_and_initialize_object at 0x8009803C. */
void tick_countdown_and_initialize_record(struct TownPlayerRecord *, struct ObjectPosition *, struct SpriteFrameState *);

#endif
