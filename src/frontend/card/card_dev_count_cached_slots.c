#include "common.h"
#include "frontend/card.h"

/* Return how many of the five cached card slot headers are marked occupied. */
s32 card_dev_count_cached_slots(void) {
    s32 count;
    s32 index;
    s32 marker;

    count = 0;
    index = 0;
    do {
        marker = card_slot_header_cache[index].marker;
        index++;
        if (marker != 0) {
            count++;
        }
    } while (index < CARD_SLOT_COUNT);

    return count;
}
