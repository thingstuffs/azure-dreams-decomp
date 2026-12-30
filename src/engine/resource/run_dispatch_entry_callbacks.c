#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/resource.h"
#include "slus.h"

int count_null_terminated_pointers(void **entries) {
    int count;

    count = 0;
    if (entries[0] != NULL) {
        do {
            entries++;
            count++;
        } while (*entries != NULL);
    }
    return count;
}

/* Runs the selected resource entry's callbacks until the null terminator or until
 * runtime_dispatch_state.transition_requested is set; returns 1 only in the second case.
 */
s32 run_dispatch_entry_callbacks(u16 entry_id) {
    DispatchResourceRecord *entry;
    DispatchEntryHandlers *handler;

    entry = dispatch_resource_records + entry_id;
    handler = entry->handlers;
    if (handler != NULL) {
        SceneUpdateCallback *callback = handler->callbacks;
        if (callback != NULL) {
            while ((*callback) != NULL) {
                (*callback)();
                if (runtime_dispatch_state.transition_requested != 0) {
                    return 1;
                }
                callback++;
            }
        }
    }
    return 0;
}
