#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/list_setup.h"
#include "town/player/object_setup.h"
#include "town/menu.h"
#include "town/player/object.h"
#include "town/scene.h"

/* Sets up the effect object at three quarters of its size. */
void init_scaled_effect_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    LitMeshSprite *mesh = (LitMeshSprite *)sprite;

    NODE_HEADER(object)->update_callback = &retire_object_on_check_or_callback;
    object->state_callback = NULL;
    init_and_register_lit_mesh(object, mesh, 0x48);
    init_scene_collider_face_no_carry(&object->collider.head, position, &scaled_effect_object_bounds);
    mesh->scale[2] = 0xC00;
    mesh->scale[1] = ONE * 3 / 4;
    mesh->scale[0] = ONE * 3 / 4;
}
