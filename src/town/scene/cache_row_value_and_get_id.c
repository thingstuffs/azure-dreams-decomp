#include "common.h"
#include "town/scene.h"

#include "town/data.h"
#include "town/scene/service/carpenter_row_data.h"

/* Cache the current carpenter row index and return its result. */
s32 cache_row_value_and_get_id(void) {
    carpenter_cached_row_index = carpenter_current_row_pointer->cached_value;
    return carpenter_current_row_pointer->result_id;
}
