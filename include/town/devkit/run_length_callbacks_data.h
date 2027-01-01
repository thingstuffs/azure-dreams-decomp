#ifndef TOWN_DEVKIT_RUN_LENGTH_CALLBACKS_DATA_H
#define TOWN_DEVKIT_RUN_LENGTH_CALLBACKS_DATA_H

#include "town/devkit/flag_callbacks.h"

typedef DevkitFlagCallbacks TownCallbackTable;

/* The routine numbered by the count of set flags at the head of the list is called. */
extern const TownCallbackTable devkit_run_length_callbacks;

#endif
