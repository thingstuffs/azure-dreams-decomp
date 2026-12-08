#include "common.h"
#include "town/map.h"

/* Returns the sign of a two-component dot product using record coefficients truncated from 12-bit fractional values. */
s32 sign_of_q12_dot_product(s32 recordTableAddress, s32 recordIndexOrCoefficient, s16 *weights) {
    s32 firstScale;
    s32 firstProduct;
    s32 secondScale;
    s32 dotProductSign;
    s32 secondProduct;

    recordIndexOrCoefficient = (recordIndexOrCoefficient << 4) + recordTableAddress;
    firstScale = *(s32 *)recordIndexOrCoefficient;
    firstProduct = weights[0];
    if (firstScale < 0) {
        firstScale += 4095;
    }
    firstScale >>= 12;
    firstProduct *= firstScale;
    recordIndexOrCoefficient = *(s32 *)(recordIndexOrCoefficient + 4);
    secondProduct = weights[1];
    secondScale = recordIndexOrCoefficient >> 12;
    if (recordIndexOrCoefficient < 0) {
        recordIndexOrCoefficient += 4095;
        secondScale = recordIndexOrCoefficient >> 12;
    }
    secondProduct = firstProduct + secondProduct * secondScale;
    dotProductSign = 0;
    if (secondProduct != 0) {
        dotProductSign = -1;
        if (secondProduct >= 0) {
            dotProductSign = 1;
        }
    }
    return dotProductSign;
}
