#include "common.h"
#include "town/map.h"

/* Returns the sign of a two-component dot product using sample coordinates truncated from 12-bit fractional values. */
s32 sign_of_q12_dot_product(TownProbeSample *samples, s32 index, TownMapVector *weights) {
    s32 product;

    product = weights->x * (samples[index].x / 4096) + weights->y * (samples[index].y / 4096);
    if (product == 0) {
        return 0;
    }
    if (product < 0) {
        return -1;
    }
    return 1;
}
