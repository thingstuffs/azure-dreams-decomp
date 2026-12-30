#include "shared/entity.h"
#include "town/map/yorozu_props.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/vector.h"
#include "town/map/object.h"
#include "slus.h"

/* Creates a lit mesh object at the position with the given angle, mesh index and update callback; returns its node,
 * or null. */
struct ObjectNodeHeader *create_positioned_visual_object(const ObjectPosition *source_pos, void (*update)(), s32 angle,
                                                         s32 mesh_index) {
    ObjectNodeHeader *object;
    LitMeshSprite *mesh;
    ObjectPosition *position;

    object = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        register_node(object, draw_linked_lit_meshes);
        mesh = (LitMeshSprite *)object->sprite;
        object->update_callback = update;
        mesh->rotation[2] = angle;
        mesh->scale[0] = ONE;
        mesh->scale[1] = ONE;
        mesh->scale[2] = ONE;
        mesh->color.word = COLOR_NEUTRAL;
        mesh->mesh_index = mesh_index;
        position = object->position;
        position->x.v = source_pos->x.v;
        position->y.v = source_pos->y.v;
        position->z.v = source_pos->z.v;
    }
    return object;
}
