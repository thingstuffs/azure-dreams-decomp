#include "town/scene/run_threshold_handler_at_thirty.h"
#include "town/scene.h"
#include "town/player.h"

/* Runs func_80016A1C when the deepest floor is at least 30, then returns the result of processing the
 * entry. */
s32 run_threshold_handler_at_thirty(SceneObjectSet *set, s32 entry_index) {
    if (get_deepest_floor() >= 30) {
        func_80016A1C();
    }
    return process_checked_entry(set, entry_index);
}
