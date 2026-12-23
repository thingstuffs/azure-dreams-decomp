#include "common.h"
#include "town/scene.h"
#include "town/scene/list_setup_data.h"

/* Link-at-0 devkit image copy of shop_invoke_runtime_callback (src/town/shop/shop_invoke_runtime_callback.c). */


/* Invoke the runtime callback at offset 0x60 with zero. */
void invoke_runtime_callback_zero(void) {
    devkit_low_runtime_methods[0]->invoke(0);
}
