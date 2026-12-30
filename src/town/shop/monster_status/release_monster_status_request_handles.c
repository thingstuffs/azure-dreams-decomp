#include "common.h"
#include "town/shop/state.h"
#include "engine/scene/cd_cohort_types.h"

/* Processes and clears both nonzero handles, returning whether either was set. */
s32 release_monster_status_request_handles(ShopFirstCallbackObject *owner) {
    CdQueueEntry *read_handle;
    CdQueueEntry *completion_handle;
    s32 hadHandle;

    read_handle = owner->read_handle;
    hadHandle = 0;
    if (read_handle != NULL) {
        cancel_or_buffer_cd_queue_entry(read_handle);
        owner->read_handle = NULL;
        hadHandle = 1;
    }
    completion_handle = owner->completion_handle;
    if (completion_handle != NULL) {
        cancel_or_buffer_cd_queue_entry(completion_handle);
        owner->completion_handle = NULL;
        hadHandle = 1;
    }
    return hadHandle;
}
