#include "common.h"
#include "dungeon/system.h"

/* The callback table and flag pairs of one object set. */
typedef struct CallbackSequence {
    u8 pad00[0x10];
    IndexedCallbackEntry *callbacks;
    CallbackArgumentPair *pairs;
    u8 pad18[2];
    s16 pair_count;
} CallbackSequence;

/* Invokes the object's callbacks in order and returns the index of the first to return zero. */
s32 run_callbacks_until_zero_result(CallbackSequence *object)
{
    s32 callbackIndex = 0;

    dispatch_packed_value_pairs(object->pairs, object->pair_count);

    for (;;) {
        void *callbackObject = object;
        if (object->callbacks[callbackIndex].callback(callbackObject, callbackIndex) == 0)
            return callbackIndex;
        callbackIndex++;
    }
}
