#include "common.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/player/state.h"
#include "town/scene/build_selected_entry_output_g01237.h"

/* Counts listed records whose value at offset 4 passes func_8001E670. */
s32 count_listed_enabled_records(void) {
    s32 match_count;
    u8 *record_ids;
    TownIndexedValueRecord *records;

    match_count = 0;
    if (town_counted_record_ids[0] == 0) {
        return match_count;
    }
    /* BYTES: without the loop that runs once, a value that the original computes again would be reused. */
    do {
        records = town_selection_records;
    } while (0);
    record_ids = town_counted_record_ids;
    do {
        if (get_script_flag_mask(records[*record_ids].flag) != 0) {
            match_count += 1;
        }
        record_ids += 1;
    } while (*record_ids != 0);
    return match_count;
}
