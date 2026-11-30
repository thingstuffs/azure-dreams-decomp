#include "town/devkit/runtime_callback_owner_data.h"
#include "common.h"
#include "town/devkit.h"

typedef struct {
    u8 bytes[4];
} WordBytes;

typedef struct {
    u8 pad[0x50];
    s32 (*lookup)(WordBytes *);
} CallbackOwner;

extern CallbackOwner *devkit_callback_owner[4];
extern WordBytes D_80700C04;

/* Store the callback owner's result for a copy of the stored four-byte key. */
void store_callback_result_for_key(void) {
    WordBytes key;

    key = D_80700C04;
    D_807003B0 = devkit_callback_owner[0]->lookup(&key);
}
