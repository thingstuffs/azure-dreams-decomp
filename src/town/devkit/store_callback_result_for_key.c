#include "town/devkit/runtime_callback_owner_data.h"
#include "common.h"
#include "town/devkit.h"



/* Store the callback owner's result for a copy of the stored four-byte key. */
void store_callback_result_for_key(void) {
    WordBytes key;

    key = D_80700C04;
    D_807003B0 = devkit_callback_owner[0]->lookup(&key);
}
