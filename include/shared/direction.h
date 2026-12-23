#ifndef SHARED_DIRECTION_H
#define SHARED_DIRECTION_H

/* Headings and camera angles: a full turn is 0x1000; the game uses eight directions of 0x200 each. */
#define ANGLE_FULL_TURN 0x1000
#define ANGLE_STEP 0x200 /* from one direction to the next */
#define ANGLE_QUARTER_TURN 0x400
#define ANGLE_HALF_TURN 0x800

/* Which of the eight directions a heading has. */
#define FACING_DIRECTION(facing) (((facing) >> 9) & 7)

/* Which of the eight directions the camera sees for something that faces `facing`; needs shared/game_work.h. */
#define VIEW_DIRECTION(facing) (((g_game_work.view.camera_rotation.parts.viewAngle + (facing) + 0x100) >> 9) & 7)

#endif
