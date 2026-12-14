#include "common.h"

#include "slus.h"
#include "slus/data.h"
#include "engine/entity.h"

/* Selects a table value from descending object queries, with an adjustment for query 7. */
s32 select_mapped_object_status_code(struct ActorRecord *object) {
    s32 query_index;
    s32 query_base;
    u8 *result_entry;
    s32 query_table_addr;
    u8 query_id;

    query_index = 0xB;
    query_table_addr = (s32) status_code_query_effect_ids;
    query_base = query_table_addr;
    do {
        if ((func_80042900(object, *(s8 *) (query_index + query_base)) << 0x10) != 0) {
            break;
        }
        query_index--;
    } while (query_index > 0);

    query_id = *(u8 *) (query_index + query_base);
    if ((query_id == 7) && ((func_80042900(object, (s8) query_id) << 0x10) > 0)) {
        query_index--;
    }

    result_entry = mapped_object_status_codes;
    result_entry += query_index;
    return *result_entry;
}
