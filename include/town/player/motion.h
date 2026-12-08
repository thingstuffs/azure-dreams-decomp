#ifndef TOWN_PLAYER_MOTION_H
#define TOWN_PLAYER_MOTION_H
struct SpriteFrameState;
struct TownObjectRecord;
/* Prototypes of the functions defined in src/town/player/motion/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/town_object.h"
#include "records/Rec_func_80097D54_arg0.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "town/player/record.h"
#include "shared/vector.h"

struct Position;

/* clear_blocked_motion.c */
void clear_blocked_motion(ObjectPosition *state);

/* clear_player_motion_entry.c */
void clear_player_motion_entry(TownPlayerRecord *object, ObjectPosition *value);

/* copy_motion_parameters_and_reset_flag.c */
void copy_motion_parameters_and_reset_flag(struct TownPlayerRecord *record, ObjectPosition *source);

/* forward_player_motion_state.c */

/* forward_player_motion_update.c */

/* initialize_motion_action.c */

/* initialize_object_from_motion_data.c */
void initialize_object_from_motion_data(struct TownPlayerRecord *object, ObjectPosition *initializationData, struct SpriteFrameState *sprite);

/* initialize_player_motion_parameters.c */

/* move_entity_in_current_direction.c */
void move_entity_in_current_direction(TownPlayerRecord *move_state, ObjectPosition *entity, struct SpriteFrameState *finish_arg);

/* move_player_halfway_to_target.c */
void move_player_halfway_to_target(struct TownPlayerRecord *state, ObjectPosition *position, struct SpriteFrameState *context);

/* move_player_toward_target_with_timer.c */

/* step_perpendicular_to_input.c */
void step_perpendicular_to_input(ObjectPosition *position_data);

/* move_value_toward.c */
s32 step_y_toward_fixed_target(struct TownPlayerRecord *record, ObjectPosition *field_ptr, struct SpriteFrameState *other_value);

/* process_player_motion_state.c */

/* start_random_radial_spawns.c */
void start_random_radial_spawns(TownObjectRecord *record_data, ObjectPosition *placement, struct SpriteFrameState *unused_sprite);

void step_actor_plus_y_for_timer(struct TownPlayerRecord *state, ObjectPosition *object, struct SpriteFrameState *sprite);

void step_actor_minus_x_for_timer(struct TownPlayerRecord *state, ObjectPosition *object, struct SpriteFrameState *sprite);

void step_actor_plus_x_for_timer(struct TownPlayerRecord *state, ObjectPosition *object, struct SpriteFrameState *sprite);

void forward_player_motion_state(TownPlayerRecord *state, ObjectPosition *value, struct SpriteFrameState *sprite);

void forward_player_motion_update(struct TownPlayerRecord *object, ObjectPosition *value_1, struct SpriteFrameState *sprite);

void move_player_toward_target_with_timer(struct TownPlayerRecord *motion, ObjectPosition *position, struct SpriteFrameState *sprite);

void process_player_motion_state(TownPlayerRecord *object, ObjectPosition *forwardedArg1, struct SpriteFrameState *sprite);

void initialize_player_motion_parameters(struct TownPlayerRecord *record, ObjectPosition *update_value, struct SpriteFrameState *sprite);

void initialize_motion_action(struct TownPlayerRecord *entity, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

extern int motion_interpolation_direction_frames[];
extern IntVector3 player_halfway_target;

#endif
