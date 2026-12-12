#include "common.h"
#include "dungeon/system.h"

typedef struct Func8094D708Object {
    u8 pad00[0x10];
    IndexedCallbackEntry *callbacks;
    CallbackArgumentPair *pairs;
    u8 pad18[2];
    s16 pair_count;
} Func8094D708Object;

/* Invokes the object's callbacks in order and returns the index of the first to return zero. */
s32 run_callbacks_until_zero_result(Func8094D708Object *object)
{
    s32 callbackIndex = 0;
    IndexedCallback callback;

    dispatch_packed_value_pairs(object->pairs, object->pair_count);

    for (;;) {
        void *callbackObject = object;
        callback = object->callbacks[callbackIndex].callback;
        if (callback(callbackObject, callbackIndex) == 0)
            return callbackIndex;
        callbackIndex++;
    }
}
