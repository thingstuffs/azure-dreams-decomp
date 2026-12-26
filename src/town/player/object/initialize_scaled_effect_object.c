#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/list_setup.h"
#include "town/player/object_setup.h"
#include "town/menu.h"
#include "town/player/object.h"
#include "town/scene.h"


/* Initializes the object and sets its transform scale to 0xC00 on all axes. */
void initialize_scaled_effect_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    NODE_HEADER(object)->update_callback = &retire_object_on_check_or_callback;
    object->state_callback = 0;
    initialize_sprite_defaults(object, sprite, 0x48);
    init_scene_node_mode_3(&object->collider.head, position, &scaled_effect_object_bounds);
    sprite->offset_x = 0xC00;
    sprite->scale_y = ONE * 3 / 4;
    sprite->scale_x = ONE * 3 / 4;
}
