#include "common.h"
#include "town/scene.h"
#include "town/scene/object.h"
#include "town/data.h"

/* Returns 0 if town_selected_valid_entry holds nothing, 2 if check_two_or_more_home_records_and_rank_two holds, else 1. */
s32 get_selection_status_from_home_records(void) {
    if (town_selected_valid_entry[0] == 0) {
        return 0;
    }
    if (check_two_or_more_home_records_and_rank_two() != 0) {
        return 2;
    }
    return 1;
}
