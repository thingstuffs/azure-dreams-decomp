#ifndef TOWN_PLAYER_MOTION_H
#define TOWN_PLAYER_MOTION_H
struct SpriteFrameState;
struct TownObjectRecord;
/* Prototypes of the functions defined in src/town/player/motion/. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "town/player/record.h"
#include "shared/vector.h"

struct Position;

/* clear_blocked_motion.c */
void clear_blocked_motion(ObjectPosition *motion);

/* clear_player_motion_entry.c */
void clear_player_motion_entry(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* copy_motion_parameters_and_reset_flag.c */
void copy_motion_parameters_and_reset_flag(struct TownPlayerRecord *player, ObjectPosition *position);

/* forward_player_motion_state.c */

/* forward_player_motion_update.c */

/* initialize_motion_action.c */

/* initialize_object_from_motion_data.c */
void initialize_object_from_motion_data(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_player_motion_parameters.c */

/* move_entity_in_current_direction.c */
void move_entity_in_current_direction(TownPlayerRecord *move_state, ObjectPosition *position, struct SpriteFrameState *sprite);

/* move_player_halfway_to_target.c */
void move_player_halfway_to_target(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* move_player_toward_target_with_timer.c */

/* step_perpendicular_to_input.c */
void step_perpendicular_to_input(ObjectPosition *position_data);

/* move_value_toward.c */
s32 step_y_toward_fixed_target(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

/* process_player_motion_state.c */

/* start_random_radial_spawns.c */
void start_random_radial_spawns(TownObjectRecord *record_data, ObjectPosition *position, struct SpriteFrameState *unused_sprite);

void step_actor_plus_y_for_timer(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void step_actor_minus_x_for_timer(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void step_actor_plus_x_for_timer(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void forward_player_motion_state(TownPlayerRecord *player, ObjectPosition *value, struct SpriteFrameState *sprite);

void forward_player_motion_update(struct TownPlayerRecord *player, ObjectPosition *value_1, struct SpriteFrameState *sprite);

void move_player_toward_target_with_timer(struct TownPlayerRecord *motion, ObjectPosition *position, struct SpriteFrameState *sprite);

void process_player_motion_state(TownPlayerRecord *player, ObjectPosition *forwardedArg1, struct SpriteFrameState *sprite);

void initialize_player_motion_parameters(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void initialize_motion_action(struct TownPlayerRecord *entity, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

extern u8 *motion_interpolation_direction_frames[];
extern IntVector3 player_halfway_target;

#endif
