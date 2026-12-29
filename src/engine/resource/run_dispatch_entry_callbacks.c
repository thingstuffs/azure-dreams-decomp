#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/resource.h"
#include "slus.h"

/* Count entries in a NULL-terminated pointer array. */
int count_null_terminated_pointers(void **entries)
{
    int count;

    count = 0;
    if (entries[0] != 0) {
        do {
            entries++;
            count++;
        } while (*entries != 0);
    }
    return count;
}

/* Runs the selected resource entry's callbacks until the null terminator or until
 * runtime_dispatch_state.transition_requested is set; returns 1 only in the second case.
 */
s32 run_dispatch_entry_callbacks(u16 entry_id)
{
    DispatchResourceRecord *entry;
    DispatchEntryHandlers *handler;

    entry = dispatch_resource_records + entry_id;
    handler = entry->handlers;
    if (handler != 0) {
        SceneUpdateCallback *callback = handler->callbacks;
        if (callback != 0) {
            while ((*callback) != 0) {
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
