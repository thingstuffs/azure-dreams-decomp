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

/* reset_player_motion_and_mode_dispatch.c */
void reset_player_motion_and_mode_dispatch(TownPlayerRecord *player, ObjectPosition *position,
                                           struct SpriteFrameState *sprite);

/* copy_motion_parameters_and_reset_flag.c */
void copy_motion_parameters_and_reset_flag(struct TownPlayerRecord *player, ObjectPosition *position);

/* start_player_step_out_and_back.c */
void start_player_step_out_and_back(struct TownPlayerRecord *player, ObjectPosition *position,
                                    struct SpriteFrameState *sprite);

/* move_entity_in_current_direction.c */
void move_entity_in_current_direction(TownPlayerRecord *move_state, ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

/* move_player_halfway_to_target.c */
void move_player_halfway_to_target(struct TownPlayerRecord *player, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);

/* step_perpendicular_to_input.c */
void step_perpendicular_to_input(ObjectPosition *position_data);

/* step_y_toward_fixed_target.c */
s32 step_y_toward_fixed_target(struct TownPlayerRecord *player, ObjectPosition *position,
                               struct SpriteFrameState *sprite);

/* start_random_radial_spawns.c */
void start_random_radial_spawns(TownObjectRecord *object, ObjectPosition *position,
                                struct SpriteFrameState *unused_sprite);

void step_actor_plus_y_for_timer(struct TownPlayerRecord *player, ObjectPosition *position,
                                 struct SpriteFrameState *sprite);

void step_actor_minus_x_for_timer(struct TownPlayerRecord *player, ObjectPosition *position,
                                  struct SpriteFrameState *sprite);

void step_actor_plus_x_for_timer(struct TownPlayerRecord *player, ObjectPosition *position,
                                 struct SpriteFrameState *sprite);

/* player.c has two entry points for the same standing motion. */
void forward_player_motion_state(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);
void forward_player_motion_update(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

void move_player_toward_target_with_timer(struct TownPlayerRecord *player, ObjectPosition *position,
                                          struct SpriteFrameState *sprite);

void restore_player_drawing_and_stand(TownPlayerRecord *player, ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

void init_player_motion_parameters(struct TownPlayerRecord *player, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);

void init_motion_action(struct TownPlayerRecord *entity, struct ObjectPosition *position,
                        struct SpriteFrameState *sprite);

extern u8 *motion_interpolation_direction_frames[];
extern IntVector3 player_halfway_target;

/* player.c */
void noop_update(void);

#endif
