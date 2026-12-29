#include "common.h"
#include "town/map.h"

/* Returns -1, 0 or 1: the sign of the dot product of the weights with a sample's X and Y divided by 4096. */
s32 sign_of_q12_dot_product(TownProbeSample *samples, s32 index, SVECTOR *weights) {
    s32 product;

    product = weights->vx * (samples[index].x / 4096) + weights->vy * (samples[index].y / 4096);
    if (product == 0) {
        return 0;
    }
    if (product < 0) {
        return -1;
    }
    return 1;
}
