#ifndef TOWN_PLAYER_POSITION_H
#define TOWN_PLAYER_POSITION_H
struct TownPlayerRecord;
struct TownObjectRecord;
struct SpriteFrameState;
struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/player/position/. */

#include "common.h"
#include "town/player/interaction_updates.h"
#include "town/player/coordinates.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "shared/vector.h"

struct PlayerMotionBounds;
struct TownRectangle;
struct TownObject;

/* Current collision-probe position and its displacement from the preceding position. */
extern ObjectPosition town_collision_motion;

/* add_motion_deltas_to_position.c */
void add_motion_deltas_to_position(ObjectPosition *motion);

/* approach_linked_position_until_timeout.c */
void approach_linked_position_until_timeout(struct TownPlayerRecord *player, ObjectPosition *position,
                                            struct SpriteFrameState *sprite);

/* approach_move_target_until_timeout.c */
void approach_move_target_until_timeout(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                        struct SpriteFrameState *sprite);

/* motion_bounds.c */
s32 clamp_coordinates_to_bounds(s32 *x_ptr, s32 *y_ptr);

/* motion_bounds.c */
void expand_bounds_to_inset_rectangle(struct PlayerMotionBounds *bounds, struct TownRectangle *rect);

/* follow_linked_position_until_timeout.c */
void follow_linked_position_until_timeout(struct TownPlayerRecord *player, ObjectPosition *position,
                                          struct SpriteFrameState *sprite);

/* resolve_collision_axis_order.c */
void resolve_collision_axis_order(ObjectPosition *position);

/* interpolate_position_by_angle_offset.c */
void interpolate_position_by_angle_offset(struct TownPlayerRecord *player, ObjectPosition *position);

/* query_larger_position_result.c */
s16 query_larger_position_result(ObjectPosition *position);

/* face_player_target_in_own_frames.c */
void face_player_target_in_own_frames(struct TownPlayerRecord *player, ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

/* store_position_and_compute_delta.c */
void store_position_and_compute_delta(ObjectPosition *position);

void move_player_to_target_on_ground(struct TownPlayerRecord *player, ObjectPosition *position,
                                     struct SpriteFrameState *sprite);

void fall_player_until_ground(struct TownPlayerRecord *player, ObjectPosition *position,
                              struct SpriteFrameState *sprite);

void move_position_toward_target_and_finish(struct TownPlayerRecord *player, ObjectPosition *position,
                                            struct SpriteFrameState *sprite);

void refresh_object_position_and_initialize(struct TownPlayerRecord *player, ObjectPosition *position,
                                            struct SpriteFrameState *sprite);

#endif
