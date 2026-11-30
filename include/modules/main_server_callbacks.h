#ifndef MODULES_MAIN_SERVER_CALLBACKS_H
#define MODULES_MAIN_SERVER_CALLBACKS_H

#include "common.h"

/* D_80020034 / D_80020048: event index zero is null; indices 1..4
 * receive no arguments and return the next card operation status. */
typedef s32 (*card_event_callback_fn)(void);

#include "main.h"
s32 card_boot_timeout_operation(void);

#endif
