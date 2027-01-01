#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/list_setup.h"
#include "town/player/object_setup.h"
#include "town/menu.h"
#include "town/player/object.h"
#include "town/scene.h"

/* Sets up an object at unit scale that runs start_effect_when_bookshelf_fell, with bookshelf_effect_object_bounds as
 * its collider. */
void init_bookshelf_fall_effect_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    LitMeshSprite *mesh = (LitMeshSprite *)sprite;

    NODE_HEADER(object)->update_callback = retire_object_on_check_or_callback;
    object->state_callback = &start_effect_when_bookshelf_fell;
    init_and_register_lit_mesh(object, mesh, 0xA);
    init_scene_collider_face_no_carry(&object->collider.head, position, &bookshelf_effect_object_bounds);
    mesh->scale[2] = ONE;
    mesh->scale[1] = ONE;
    mesh->scale[0] = ONE;
    mesh->rotation[0] = 0;
}
