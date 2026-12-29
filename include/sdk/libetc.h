/* Stand-in declarations for the Psy-Q SDK library libetc. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBETC_H
#define SDK_LIBETC_H

#include "common.h"

s32 ResetCallback(void);
s32 SetVideoMode(s32);
s32 VSync(s32);

s32 DMACallback(s32, void (*)(void));

/* VSync selects a field wait or a timing query. */
enum VSyncMode {
    VSYNC_WAIT_NEXT = 0, /* Wait for the next vertical blank */
    VSYNC_QUERY_ELAPSED = 1, /* Read elapsed display timing without waiting for the next field */
    VSYNC_WAIT_TWO_FIELDS = 2, /* Wait for the two-field display interval */
};

#endif
