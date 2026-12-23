#include "common.h"
#include "engine/script.h"
#include "town/person/object.h"
#include "town/scene/object.h"
#include "shared/object_flags.h"


/* On a zero result, process the object and set its flag and the global flag. */
void process_transform_object_on_zero(TownObjectRecord *object, s32 value, s32 options, s32 mode) {
    if (service_script_controller() == 0) {
        unlink_scene_list_node(object);
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
