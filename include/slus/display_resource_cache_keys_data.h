#ifndef SLUS_DISPLAY_RESOURCE_CACHE_KEYS_DATA_H
#define SLUS_DISPLAY_RESOURCE_CACHE_KEYS_DATA_H

#include "common.h"

/* Four (species, palette) pairs of signed halfwords at 0x80083D78; a species of -1 marks a pair as not valid. */
extern s16 display_resource_cache_keys[8];

/* Each display_resource_cache_keys row holds a species and palette in signed halfwords. */
enum StatusKeyField {
    STATUS_KEY_SPECIES = 0, /* Match the picture’s species code or invalidate the cache slot */
    STATUS_KEY_PALETTE = 1, /* Match the palette index for the cached picture */
    STATUS_KEY_STRIDE = 2, /* Advance by one species and palette pair for each slot */
};

#endif
