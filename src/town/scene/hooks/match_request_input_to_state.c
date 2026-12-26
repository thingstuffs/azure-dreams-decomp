#include "common.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Gives the same answer as is_object_set_in_chosen_building; it only asks a second time when the first answer is yes. */
s32 check_object_set_in_chosen_building(SceneObjectSet *set) {
    if (is_object_set_in_chosen_building(set) == 0) {
        return 0;
    }
    return is_object_set_in_chosen_building(set);
}
