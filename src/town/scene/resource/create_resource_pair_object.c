#include "common.h"
#include "shared/object_node.h"
#include "town/scene/resource.h"
#include "town/devkit/old_minigame_imports.h"



/* Initialize the resource pair and assign data to the created object. */
s32 create_resource_pair_object(void) {
    ObjectNodeHeader *object;

    func_8003B0B8(gym_test_string_format, gym_test_format_argument);
    object = func_800373DC(2);
    if (object == 0) {
        return 0;
    }
    object->update_callback = D_8052B2A4;
    return 0;
}
