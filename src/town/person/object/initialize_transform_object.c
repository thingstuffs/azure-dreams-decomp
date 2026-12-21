#include "town/person/slot_callbacks.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "town/data.h"



/* Initialize the object's handler and values from its configuration bytes. */
void initialize_transform_object(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    NODE_HEADER(object)->update_callback = finalize_transform_object_or_callback;
    object->slot = object->variant;
    object->state_callback.as_s32 = transform_object_state_callbacks[((u8)(object->state_index))];
}
