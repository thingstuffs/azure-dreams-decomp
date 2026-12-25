#include "town/devkit/runtime_callback_owner_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"


/* Store the callback owner's result for a copy of the stored four-byte key. */
void store_callback_result_for_key(void) {
    u8 key[4] = { 9, 22, 0, 0 };

    devkit_callback_lookup_result = devkit_callback_owner[0]->lookup(key);
}
