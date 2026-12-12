#include "common.h"
#include "town/scene/home_value_records.h"
#include "town/scene.h"

/* Copies two 16-bit values into the destination's paired fields. */
void copy_town_record_pair_fields(TownSpawnEntry *dest, const TownSpawnOffset *src) {
    dest->x_offset = src->x;
    dest->y_offset = src->y;
}
