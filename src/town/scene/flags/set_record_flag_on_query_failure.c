#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/scene/object.h"

/* Set the record flag 0x8000 when the query returns zero and return the query result. */
s32 set_record_flag_on_query_failure(TownObjectSet *record_field, s32 query_value) {
    s32 query_result;

    query_result = process_checked_entry(record_field, query_value);
    if (query_result == 0) {
        record_field[-1].flags |= 0x8000;
    }
    return query_result;
}
