#include "common.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/list_setup.h"
#include "town/player/object_setup.h"
#include "town/menu.h"
#include "town/player/object.h"
#include "town/scene.h"


extern void start_effect_when_bookshelf_fell(struct TownObjectRecord *object);
extern M2C_UNK bookshelf_effect_object_bounds;

/* Initializes object callbacks and state, then sets unit scale. */
void initialize_unit_scale_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *transform) {
    NODE_HEADER(object)->update_callback = retire_object_on_check_or_callback;
    object->state_callback.as_pv = &start_effect_when_bookshelf_fell;
    initialize_sprite_defaults(object, transform, 0xA);
    init_scene_node_mode_3(object, position, &bookshelf_effect_object_bounds);
    transform->offset_x = 0x1000;
    transform->scale_y = 0x1000;
    transform->scale_x = 0x1000;
    transform->angle_x = 0;
}
