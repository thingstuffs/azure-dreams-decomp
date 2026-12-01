#ifndef TOWN_OVL_6F48D0_H
#define TOWN_OVL_6F48D0_H
#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"

typedef void (*Callback)(void);
typedef struct CallbackEntry {
    Callback callback;
    void *data;
} CallbackEntry;

#endif
