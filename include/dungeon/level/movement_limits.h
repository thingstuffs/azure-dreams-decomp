#ifndef DUNGEON_LEVEL_MOVEMENT_LIMITS_H
#define DUNGEON_LEVEL_MOVEMENT_LIMITS_H

/* Results of check_movement_clearance_and_height. Heights grow downwards. check_directional_move_and_terrain returns
 * only three of the values: MOVE_BLOCKED, 1 for a free tile with a floor at or below height - height_offset, and -1 for
 * a tile that is occupied, off the map or without a floor. */
enum MovementCheck {
    MOVE_OCCUPIED = -1, /* another actor stands on the tile */
    MOVE_BLOCKED = 0, /* wall, closed diagonal corner, blocked or Holy Beam tile, no floor, or a Holy Beam room entered
                       * from outside the rooms by an actor not on the player's side;
                       * check_movement_clearance_and_height also stops at a hover-only tile */
    MOVE_LEVEL = 1, /* free, same height */
    MOVE_DOWN = 2, /* free, the floor there is lower */
    MOVE_UP = 3, /* free, the floor there is higher */
};

/* Results of classify_adjacent_tile_height, for the player's own steps */
enum StepCheck {
    STEP_BLOCKED = -2, /* closed diagonal corner, blocked tile or no floor: the player pushes against it */
    STEP_OCCUPIED = -1, /* another actor stands on the tile, the player pushes too; a familiar that can still act in this turn does not count */
    STEP_NONE = 0, /* no face on the tile, or a tile only for hovering actors */
    STEP_LEVEL = 1, /* free, same height */
    STEP_DOWN = 2, /* free, the floor there is lower */
    STEP_UP = 3, /* free, the floor there is higher */
    STEP_DROP = 4, /* free, more than two height steps lower: no fast walking over the edge */
    STEP_FROG_HOP = 5 /* set by the frog's step itself: it hops onto any free tile but a drop, unless the log is being restored or it runs (circle button, when allowed) */
};

#define TILE_SHIFT 6 /* a tile number shifted left by it is the world position of the tile's low edge; shifted right, a world position is a tile number */
#define TILE_SIZE 0x40 /* width of a map tile in world units */
#define HEIGHT_STEP 0x20 /* how far above the actor a floor may lie and still be stepped on */
#define TERRAIN_NO_FLOOR 0x200 /* larger floor heights mean that there is no floor: the terrain query returns 0x400. Callers differ on 0x200 itself */
#define TERRAIN_FROM_TOP (-0x400) /* search limit for the terrain query far above the floors: finds the highest one */

/* Alignment mask for horizontal world coordinates used by terrain probes. */
enum TileProbeMask {
    HALF_TILE_COORD_MASK = 0xFFE0, /* Keep the low halfword of a world coordinate aligned to a half-tile boundary */
};

/* Interior map scans stop before the high border on either axis. */
enum DungeonInteriorBound {
    DUNGEON_INTERIOR_END = 0x3F, /* Stop before the border when visiting playable tiles */
};

/* Exclusive limit for a difference of one terrain height step. */
enum HeightStepLimit {
    HEIGHT_STEP_LIMIT = 0x21, /* Reject a difference greater than one height step */
};

/* The horizontal axes of the flight destination use the same offset from each tile edge. */
enum TileCenterOffset {
    TILE_CENTER_OFFSET = 32, /* Aim the landing at the middle of the destination tile along each axis */
};

#endif
