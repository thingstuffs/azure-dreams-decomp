#ifndef FRONTEND_LIBCARD_EVENT_CALLBACKS_H
#define FRONTEND_LIBCARD_EVENT_CALLBACKS_H

#include "common.h"

/* Event index zero is null; indices 1..4 receive no arguments and return the next card operation status. */
typedef s32 (*card_event_callback_fn)(void);

#include "main.h"

#endif
