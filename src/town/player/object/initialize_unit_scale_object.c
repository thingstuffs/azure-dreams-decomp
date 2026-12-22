#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/list_setup.h"
#include "town/player/object_setup.h"
#include "town/menu.h"
#include "town/player/object.h"
#include "town/scene.h"


/* Initializes object callbacks and state, then sets unit scale. */
void initialize_unit_scale_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    NODE_HEADER(object)->update_callback = retire_object_on_check_or_callback;
    object->state_callback = &start_effect_when_bookshelf_fell;
    initialize_sprite_defaults(object, sprite, 0xA);
    init_scene_node_mode_3(&object->collider.head, position, &bookshelf_effect_object_bounds);
    sprite->offset_x = 0x1000;
    sprite->scale_y = 0x1000;
    sprite->scale_x = 0x1000;
    sprite->angle_x = 0;
}
