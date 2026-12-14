#include "frontend/card/server_imports.h"
#include "common.h"
#include "town/devkit.h"

/* Prepare state and process the target with fixed parameters 63 and 0. */
void reinit_card_and_write_sector(s32 target) {
    s32 saved_target = target;

    _new_card_804086CC();
    _card_write_804086BC(saved_target, 63, 0);
}
