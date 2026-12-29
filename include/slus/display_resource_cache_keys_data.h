#ifndef SLUS_DISPLAY_RESOURCE_CACHE_KEYS_DATA_H
#define SLUS_DISPLAY_RESOURCE_CACHE_KEYS_DATA_H

#include "common.h"

/* Four (species, palette) pairs of signed halfwords at 0x80083D78; a species of -1 marks a pair as not valid. */
extern s16 display_resource_cache_keys[8];

#endif
