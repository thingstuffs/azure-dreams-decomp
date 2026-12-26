#ifndef SHARED_PAD_BUTTONS_H
#define SHARED_PAD_BUTTONS_H

/* Digital pad buttons, as read_combined_controller_buttons packs them. */
#define PAD_L2 0x1
#define PAD_R2 0x2
#define PAD_L1 0x4
#define PAD_R1 0x8
#define PAD_TRIANGLE 0x10
#define PAD_CIRCLE 0x20
#define PAD_CROSS 0x40
#define PAD_SQUARE 0x80
#define PAD_SELECT 0x100
#define PAD_START 0x800
#define PAD_UP 0x1000
#define PAD_RIGHT 0x2000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000
#define PAD_DIRECTIONS 0xF000 /* any direction button */
#define PAD_SECOND(b) ((b) << 16) /* the same button of the second controller */

#endif
