#ifndef TOWN_DEVKIT_FLAG_CALLBACKS_H
#define TOWN_DEVKIT_FLAG_CALLBACKS_H

#include "common.h"

typedef s32 (*DevkitFlagCallback)(s32);

typedef struct DevkitFlagCallbacks {
    DevkitFlagCallback entry[3];
} DevkitFlagCallbacks;

extern DevkitFlagCallbacks devkit_leading_flag_callbacks;

#endif
