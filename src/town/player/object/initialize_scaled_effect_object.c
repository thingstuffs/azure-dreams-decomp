#include "common.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/list_setup.h"
#include "town/player/object_setup.h"
#include "town/menu.h"
#include "town/player/object.h"
#include "town/scene.h"

extern M2C_UNK scaled_effect_object_bounds;

/* Initializes the object and sets its transform scale to 0xC00 on all axes. */
void initialize_scaled_effect_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *transform) {
    NODE_HEADER(object)->update_callback = &retire_object_on_check_or_callback;
    object->state_callback.as_s32 = 0;
    initialize_sprite_defaults(object, transform, 0x48);
    init_scene_node_mode_3(object, position, &scaled_effect_object_bounds);
    transform->offset_x = 0xC00;
    transform->scale_y = 0xC00;
    transform->scale_x = 0xC00;
}
