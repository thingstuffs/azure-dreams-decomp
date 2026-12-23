#include "common.h"

#include "slus.h"
#include "slus/data.h"
#include "engine/entity.h"

/* Selects a table value from descending object queries, with an adjustment for query 7. */
s32 select_mapped_object_status_code(struct ActorRecord *actor) {
    s32 query_index;
    u8 *result_entry;
    u8 query_id;

    for (query_index = 0xB; query_index > 0; query_index--) {
        if ((s16)get_entity_effect_value(actor, status_code_query_effect_ids[query_index]) != 0) {
            break;
        }
    }

    query_id = status_code_query_effect_ids[query_index];
    if ((query_id == 7) && ((s16)get_entity_effect_value(actor, (s8) query_id) > 0)) {
        query_index--;
    }

    result_entry = mapped_object_status_codes;
    result_entry += query_index;
    return *result_entry;
}
