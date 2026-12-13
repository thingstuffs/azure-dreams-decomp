#include "common.h"
#include "town/scene.h"
#include "town/system.h"
#include "town/scene/object.h"

/* Notify the object, then run its callbacks in order until one returns zero; return that index. */
s32 run_callbacks_until_zero(TownObjectSet *object) {
    s32 i;

    /* These images store pairs of flag IDs at +0x14. */
    clear_listed_flag_pairs((s16 *)object->flag_dependencies, object->flag_dependency_count);
    for (i = 0;; i++) {
        if (object->choices[i].predicate(object, i) == 0) {
            return i;
        }
    }
}
