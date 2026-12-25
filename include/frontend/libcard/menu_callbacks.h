#ifndef FRONTEND_LIBCARD_MENU_CALLBACKS_H
#define FRONTEND_LIBCARD_MENU_CALLBACKS_H

#include "common.h"

struct CardSlotMenuState;

/* Memory-card menu action receiving the selected menu object; no return value. */
typedef void (*card_boot_menu_action_fn)(struct CardSlotMenuState *menu);

#endif
