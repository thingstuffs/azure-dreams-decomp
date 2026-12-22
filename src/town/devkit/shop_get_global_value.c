#include "common.h"
#include "town/devkit.h"

/* Returns the stored runtime word. */
s32 read_stored_runtime_word(void) {
    return devkit_stored_runtime_word;
}
