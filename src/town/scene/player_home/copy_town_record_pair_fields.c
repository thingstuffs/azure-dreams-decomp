#include "common.h"
#include "town/scene/home_value_records.h"
#include "town/scene.h"

/* Copies the offsets of a spawn layout into a spawn entry. */
void copy_spawn_xy_offsets(TownSpawnEntry *dest, const TownSpawnOffset *src) {
    dest->x_offset = src->x;
    dest->y_offset = src->y;
}
