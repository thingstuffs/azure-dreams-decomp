#ifndef SHARED_PAD_STATE_H
#define SHARED_PAD_STATE_H
#include "shared/pad_buttons.h"

/* The controller words of GameWork, written by update_controller_buttons_and_triggers at each poll. */
typedef struct ControllerButtonHistory {
    unsigned int held;
    int previous;
    unsigned int pressed;
} ControllerButtonHistory;

#endif
