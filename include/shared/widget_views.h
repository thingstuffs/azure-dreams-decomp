#ifndef SHARED_WIDGET_VIEWS_H
#define SHARED_WIDGET_VIEWS_H
#include "common.h"


/* Exact access views shared across registered binary consumers. */
/* Unsigned high coordinate half at +A used by menu placement. */

/* Menu widget projection exposing the +8 component pointer. */

/* Signed high coordinate half at +A used by menu row and icon placement. */

/* Card-menu callback record projection. Callback data is passed at +0x10;
 * card_dev_*_wait_countdown and card_boot_wait_before_* subtract 0x10 and
 * decrement the signed counter at +0x4C. The child-label setup routines
 * install the same kind of raw callback/table pointer at +0. No allocation
 * extent is inferred; consumers use pointers, never this type's stride. */

#endif
