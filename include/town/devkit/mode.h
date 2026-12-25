#ifndef TOWN_DEVKIT_MODE_H
#define TOWN_DEVKIT_MODE_H

#include "common.h"
#include "town/devkit/runtime_callback_owner_data.h"

/* The four-byte key of a lookup in the host's service table. */
typedef struct DevkitLookupKey {
    u8 bytes[4];
} DevkitLookupKey;

typedef struct OverlayWork {
    s32 kind;
    s32 mode;
} OverlayWork;

/* Linked at 0x12F0, its offset in the devkit state block: the users add its address to the block's. */
extern OverlayWork devkit_state_overlay_work;
extern DevkitLookupKey devkit_kind_lookup_key;

int set_overlay_mode_to_nine(void);

#endif
