/* Stand-in declarations for the Psy-Q SDK library libetc. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
/* Generated call contracts; maintained by tools/headers. */
#ifndef SDK_LIBETC_H
#define SDK_LIBETC_H

#include "common.h"

s32 ResetCallback(void);
s32 SetVideoMode(s32);
s32 VSync(s32);

void *DMACallback(s32, void (*)(void));

#endif
