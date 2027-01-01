#include "common.h"
#include "frontend/card.h"

void card_boot_set_command_panel_owner(struct ObjectNodeHeader **dest, struct ObjectNodeHeader *owner) {
    *dest = owner;
}
