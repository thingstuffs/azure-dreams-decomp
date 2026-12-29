#ifndef SHARED_DIRECTION_H
#define SHARED_DIRECTION_H

/* Headings and camera angles: a full turn is 0x1000; the game uses eight directions of 0x200 each. */
#define ANGLE_FULL_TURN 0x1000
#define ANGLE_STEP 0x200 /* from one direction to the next */
#define ANGLE_QUARTER_TURN 0x400
#define ANGLE_HALF_TURN 0x800
#define ANGLE_MASK (ANGLE_FULL_TURN - 1) /* keeps an angle within one turn */
#define FACING_SIGN_BITS 0xF800 /* the half-turn bit and all higher bits of a halfword: set, they make a heading of half a turn or more negative */
#define DIRECTION_SHIFT 9 /* a heading shifted right by it is a direction, a direction shifted left is its heading: ANGLE_STEP is 1 << DIRECTION_SHIFT */
#define DIRECTION_COUNT 8
#define DIRECTION_MASK 7 /* keeps a direction within the eight */

/* Which of the eight directions a heading has. */
#define FACING_DIRECTION(facing) (((facing) >> DIRECTION_SHIFT) & DIRECTION_MASK)

/* The direction nearest to an angle. */
#define NEAREST_DIRECTION(angle) ((((angle) + ANGLE_STEP / 2) >> DIRECTION_SHIFT) & DIRECTION_MASK)

/* Which of the eight directions the camera sees for something that faces `facing`; needs shared/game_work.h. */
#define VIEW_DIRECTION(facing) NEAREST_DIRECTION(g_game_work.view.camera_rotation.parts.viewAngle + (facing))

#define VIEW_DIRECTION_FRONT 2 /* VIEW_DIRECTION of something that faces the camera */

/* Gives a sprite its table of frames for the eight directions and shows the one that the camera sees for something that faces `facing`.
 * sprite and frames are read twice: names and members only. Use it as a statement of its own inside braces. */
#define SELECT_VIEW_FRAMES(sprite, frames, facing) { (sprite)->frameTable = (frames); select_sprite_entry(sprite, (frames)[VIEW_DIRECTION(facing)], 0); }

/* Map directions index dir_step_x and dir_step_y and encode the result of get_direction_to_player. */
enum MapDirection {
    MAP_DIR_POS_X = 0, /* Step toward increasing X */
    MAP_DIR_POS_X_POS_Y = 1, /* Step toward increasing X and increasing Y */
    MAP_DIR_POS_Y = 2, /* Step toward increasing Y */
    MAP_DIR_NEG_X_POS_Y = 3, /* Step toward decreasing X and increasing Y */
    MAP_DIR_NEG_X = 4, /* Step toward decreasing X */
    MAP_DIR_NEG_X_NEG_Y = 5, /* Step toward decreasing X and decreasing Y */
    MAP_DIR_NEG_Y = 6, /* Step toward decreasing Y */
    MAP_DIR_POS_X_NEG_Y = 7, /* Step toward increasing X and decreasing Y */
    MAP_DIR_COINCIDENT = 9, /* Return no step when both coordinates already match the player */
};

/* Mask for the byte offset of an eight-way heading in a halfword direction table. */
enum DirectionByteOffset {
    /* Keep the three direction bits at halfword spacing after shifting a heading by eight */
    DIR_STEP_BYTE_MASK = 0xE,
};

/* Parity of the eight-way direction index. */
enum DirectionBits {
    DIRECTION_DIAGONAL_BIT = 1, /* Odd direction indices step along both map axes */
};

/* Offsets added to or subtracted from an eight-way direction index. */
enum DirectionTurn {
    DIRECTION_QUARTER_TURN = 2, /* Turn to a perpendicular direction, reversing the turn when subtracted */
    DIRECTION_HALF_TURN = 4, /* Reverse the direction or switch between the two perpendicular alternatives */
};

/* Bits of an angle that select one of eight headings. */
enum HeadingMask {
    ANGLE_OCTANT_MASK = 0xE00, /* Keep only whole direction steps within one turn */
};

/* Low angle bits giving the position within a half turn. */
enum AnglePhaseMask {
    ANGLE_HALF_TURN_MASK = 0x7FF, /* The low eleven bits: an angle within half a turn */
};

/* Shift for reading the quadrant of a fixed-point heading. */
enum AngleQuadrantShift {
    ANGLE_QUADRANT_SHIFT = 0xA, /* Discard the angle within a quarter turn before testing quadrant bits */
};

/* A facing angle is aligned to an eight-way direction before the player turns. */
enum FacingAlignment {
    FACING_STEP_MASK = 0xFE00, /* Round a halfword heading down to a multiple of ANGLE_STEP */
};

#endif
