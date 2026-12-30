#ifndef SHARED_DUNGEON_HEIGHT_QUERY_H
#define SHARED_DUNGEON_HEIGHT_QUERY_H
#include "common.h"
struct ActorRecord;
struct SpriteFrameState;
/* The current tile check takes world coordinates. The diagonal side check takes tile coordinates. */
s16 is_position_blocked_or_without_floor(u16 x, u16 y, s16 z);
s16 check_diagonal_side_height(u16 direction, s16 tile_x, s16 tile_y, s16 height);

/* May an actor step from its tile in the direction of move_angle? Both also ask whether another actor stands on the
 * target tile; the second also tells a level, a lower and a higher floor apart. */
s16 check_directional_move_and_terrain(s16 move_angle, struct SpriteFrameState *sprite, struct ActorRecord *body,
                                       u16 height_offset);
s16 check_movement_clearance_and_height(s16 move_angle, struct SpriteFrameState *sprite, struct ActorRecord *actor,
                                        s16 height_offset);

s32 get_tile_base_height_at_coordinates(u16 x, u16 y);

#endif
