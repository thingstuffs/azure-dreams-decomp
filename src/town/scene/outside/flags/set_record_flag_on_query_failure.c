#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/scene/object.h"

/* Set the record flag 0x8000 when the query returns zero and return the query result. */
s32 set_record_flag_on_query_failure(SceneObjectSet *record_field, s32 query_value) {
    s32 query_result;

    query_result = process_checked_entry(record_field, query_value);
    if (query_result == 0) {
        record_field[-1].flags |= OBJECT_SET_HIDDEN;
    }
    return query_result;
}
