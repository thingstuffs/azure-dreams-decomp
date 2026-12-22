#include "common.h"
#include "shared/vector.h"
#include "sdk/libc.h"
#include "town/scene.h"

/* Blend two points using the signed weight over the absolute weight sum; return the scaled y delta. */
s32 blend_point_2s_by_signed_weight(SignedPair16 *base_point, SignedPair16 *other_point,
                                    s32 blend_weight, s32 other_weight, SignedPair16 *result_point)
{
    s32 scaled_y_delta;
    s32 other_x;
    s32 other_y;
    s32 abs_other_weight;
    s32 base_y;
    s32 total_weight;

    abs_other_weight = other_weight;
    total_weight = blend_weight;
    total_weight = abs(total_weight);
    abs_other_weight = abs(abs_other_weight);
    total_weight += abs_other_weight;
    other_x = other_point->x;
    result_point->x =
        ((u16)base_point->x)
    + ((other_x - base_point->x) * blend_weight) / total_weight;
    other_y = other_point->y;
    base_y = (u16)base_point->y;
    scaled_y_delta =
        (other_y - base_point->y) * blend_weight;
    result_point->y =
        base_y + scaled_y_delta / total_weight;
    return scaled_y_delta;
}
