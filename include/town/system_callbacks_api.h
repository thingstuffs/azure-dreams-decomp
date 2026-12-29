#ifndef TOWN_SYSTEM_CALLBACKS_API_H
#define TOWN_SYSTEM_CALLBACKS_API_H
#include "common.h"

/* Handle item menu confirmation, cancellation and repeating Up or Down input. */
struct ItemMenuInput;
void handle_item_menu_input(struct ItemMenuInput *menu);

#endif
