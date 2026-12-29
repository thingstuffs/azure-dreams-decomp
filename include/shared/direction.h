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

#endif
