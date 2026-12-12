#include "common.h"
#include "m2c_compat.h"
#include "dungeon/system.h"


void func_80016BDC(s16);                         /* extern */

/* Pass both signed 16-bit values in each pair to func_80016BDC. */
void dispatch_packed_value_pairs(CallbackArgumentPair *pairs, s32 pairCount) {
    char pad[8];
    s32 secondValue;
    s32 pairsProcessed;
    CallbackArgumentPair *currentPair;

    pairsProcessed = 0;
    if (pairCount > 0) {
        currentPair = pairs;
        do {
            pairsProcessed += 1;
            func_80016BDC(currentPair->first);
            secondValue = currentPair->second;
            currentPair++;
            func_80016BDC(secondValue);
        } while (pairsProcessed < pairCount);
    }
}
