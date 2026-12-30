#include "common.h"
#include "engine/item.h"
#include "engine/resource.h"

/* Flags each entry in a null-terminated pointer array. */
void release_null_terminated_entries(void **entries) {
    while (*entries != NULL) {
        flag_object_for_removal(*entries);
        entries++;
    }
}
