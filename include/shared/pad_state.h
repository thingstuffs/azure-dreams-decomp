#ifndef SHARED_PAD_STATE_H
#define SHARED_PAD_STATE_H
#include "shared/pad_buttons.h"

/* The menu repeat handler reads held at +0 and pressed at +8. */
/* Controller snapshot used by the memory-card menu and its key-repeat handler.
 * The card input service supplies held and newly pressed masks. */
typedef struct PadState {
    /* 0x00 */ int held; /* held controller-button bits; directions use 0x1000/0x2000/0x4000/0x8000 */
    /* 0x04 */ int unk_04;
    /* 0x08 */ int pressed; /* newly pressed controller-button bits, used for single menu actions */
} PadState;
extern PadState boot_pad_state;

/* The controller words of GameWork, written by update_controller_buttons_and_triggers at each poll. */
typedef struct ControllerButtonHistory {
    unsigned int held;
    int previous;
    unsigned int pressed;
} ControllerButtonHistory;

#endif
