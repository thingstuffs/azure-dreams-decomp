#ifndef SHARED_PAD_BUTTONS_H
#define SHARED_PAD_BUTTONS_H

/* Digital pad buttons, as read_combined_controller_buttons packs them. */
enum PadButton {
    PAD_L2 = 0x1,
    PAD_R2 = 0x2,
    PAD_L1 = 0x4,
    PAD_R1 = 0x8,
    PAD_TRIANGLE = 0x10,
    PAD_CIRCLE = 0x20,
    PAD_CROSS = 0x40,
    PAD_SQUARE = 0x80,
    PAD_SELECT = 0x100,
    PAD_START = 0x800,
    PAD_UP = 0x1000,
    PAD_RIGHT = 0x2000,
    PAD_DOWN = 0x4000,
    PAD_LEFT = 0x8000,
    PAD_DIRECTIONS = 0xF000, /* any direction button */
};

#define PAD_SECOND(b) ((b) << 16) /* the same button of the second controller */

#endif
