#ifndef DUNGEON_LEVEL_MOVEMENT_LIMITS_H
#define DUNGEON_LEVEL_MOVEMENT_LIMITS_H

/* Results of check_movement_clearance_and_height. Heights grow downwards.
 * check_directional_move_and_terrain returns only three of the values: MOVE_BLOCKED, 1 for a tile that can be entered at any
 * height, and -1 for a tile that is occupied, off the map or without a floor. */
enum MovementCheck {
    MOVE_OCCUPIED = -1, /* another actor stands on the tile */
    MOVE_BLOCKED = 0, /* wall, closed diagonal corner, blocked or Holy Beam tile, Holy Beam room, or no floor */
    MOVE_LEVEL = 1, /* free, same height */
    MOVE_DOWN = 2, /* free, the floor there is lower */
    MOVE_UP = 3, /* free, the floor there is higher */
};

#define TILE_SHIFT 6 /* a tile number shifted left by it is the world position of the tile's low edge; shifted right, a world position is a tile number */
#define TILE_SIZE 0x40 /* width of a map tile in world units */
#define HEIGHT_STEP 0x20 /* how far above the actor a floor may lie and still be stepped on */
#define TERRAIN_NO_FLOOR 0x200 /* larger floor heights mean that there is no floor: the terrain query returns 0x400. Callers differ on 0x200 itself */
#define TERRAIN_FROM_TOP (-0x400) /* search limit for the terrain query far above the floors: finds the highest one */

#endif
