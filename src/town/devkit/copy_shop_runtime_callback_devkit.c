#include "common.h"
#include "town/devkit.h"
#include "town/devkit/runtime_callback_owner_data.h"

/* Invokes the devkit shop runtime callback with zero. */

/* Invoke the runtime callback at offset 0x60 with zero. */
void copy_shop_runtime_callback_devkit(void) {
    devkit_runtime_callback_owner[0]->invoke(0);
}
