#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town.h"
#include "town/scene.h"


/* If flag 7 is set, call func_80016CD8 first; then get_deepest_floor_value(target, value). */
s32 process_entry_when_table_has_seven(SceneObjectSet *set, s32 entry_index) {
    if (town_pair_table_has_first(7) != 0) {
        func_80016CD8();
    }
    return process_checked_entry(set, entry_index);
}
