#include "common.h"
#include "town/shop/state.h"
#include "engine/scene/cd_cohort_types.h"


/* Processes and clears both nonzero handles, returning whether either was set. */
s32 release_monster_status_request_handles(ShopFirstCallbackObject *owner) {
    CdQueueEntry *firstHandle;
    CdQueueEntry *secondHandle;
    s32 hadHandle;

    firstHandle = owner->read_handle;
    hadHandle = 0;
    if (firstHandle != 0) {
        cancel_or_buffer_cd_queue_entry(firstHandle);
        owner->read_handle = 0;
        hadHandle = 1;
    }
    secondHandle = owner->completion_handle;
    if (secondHandle != 0) {
        cancel_or_buffer_cd_queue_entry(secondHandle);
        owner->completion_handle = 0;
        hadHandle = 1;
    }
    return hadHandle;
}
