#ifndef FRONTEND_CARD_EVENT_CALLBACKS_H
#define FRONTEND_CARD_EVENT_CALLBACKS_H

#include "common.h"

/* Memory-card event action called without arguments; returns the dispatcher result. */
typedef s32 (*card_dev_event_callback_fn)(void);

/* Five-entry memory-card event dispatch table stored in overlay data.
 * card_devkit_dispatch_polled_event copies the table and calls the nonzero polled-event selection. */
typedef struct card_dev_event_table {
    card_dev_event_callback_fn slot[5]; /* event-code-indexed callbacks; event code zero is skipped by the dispatcher */
} card_dev_event_table;

extern card_dev_event_table card_devkit_software_event_callbacks;
extern card_dev_event_table card_devkit_hardware_event_callbacks;
#include "frontend/card/service.h"
#include "frontend/card.h"

#endif
