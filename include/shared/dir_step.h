#ifndef SHARED_DIR_STEP_H
#define SHARED_DIR_STEP_H

#include "shared/direction.h"

/* Map grid step tables for each direction: dir_step_x = { 1, 1, 0, -1, -1, -1, 0, 1 } and dir_step_y = { 0,
 * 1, 1, 1, 0, -1, -1, -1 }. They are indexed by a direction 0..7 (an angle >> 9, with 0x1000 = one turn);
 * direction 0 steps +x and 2 steps +y. X pairs with the map grid x byte of an entity (+0x24), Y with the grid
 * y byte (+0x25) and with the second ground axis of a world position. */
extern short dir_step_x[DIRECTION_COUNT];   /* s16; plain C types so the header needs no include order */
extern short dir_step_y[DIRECTION_COUNT];

/* dir_sprite_flag: the per-direction table right after dir_step_y, { 1, 1, 0, 0, 0, 0, 0, 1 }, set for
 * directions 7, 0 and 1 (the three whose dir_step_x is +1). Dungeon and town code indexes it by an object's
 * view-relative 8-way sprite direction `(viewAngle + facing + 0x100) >> 9 & 7` and sets bit 0 of the sprite's
 * +0x14 flags word when it is non-zero, else clears it (perhaps a horizontal mirror of the shared side views,
 * not proven). Declared without a size on purpose: a size of 8 or less does not match, and the length past
 * the eight direction bytes is unknown. */
extern unsigned char dir_sprite_flag[];

/* Eight alternate facing offsets tried by the actor movement routines, in 0x1000 units per turn. */
extern short actor_turn_angle_offsets[DIRECTION_COUNT];

#endif
