#include "common.h"
#include "shared/object_node.h"
#include "town/scene/resource.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/minigame.h"

/* Creates the object that counts up and passes its count on for printing. Returns 0. */
s32 old_gym_initialize(void) {
    ObjectNodeHeader *object;

    func_8003B0B8(gym_test_string_format, gym_test_format_argument);
    object = old_minigame_allocate_flagged_object_node(NODE_SPRITE);
    if (object == NULL) {
        return 0;
    }
    object->update_callback = old_gym_count_up;
    return 0;
}
