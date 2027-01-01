#include "shared/object_node.h"
#include "slus.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/node.h"
#include "town/minigame/object.h"

/* Create a lit mesh at the supplied gym position and install its rotation callback. */
void create_gym_mesh_object(ObjectPosition *position, s32 mesh_index,
                            void (*update)(GymMeshWork *, ObjectPosition *, LitMeshSprite *),
                            struct GymState *parent) {
    ObjectNodeHeader *object;
    GymMeshWork *work;
    LitMeshSprite *mesh;

    object = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        register_node(object, draw_linked_lit_meshes);
        *object->position = *position;
        mesh = (LitMeshSprite *)object->sprite;
        work = NODE_BODY(object);
        work->parent = parent;
        object->update_callback = update;
        mesh->scale[0] = ONE;
        mesh->scale[1] = ONE;
        mesh->scale[2] = ONE;
        mesh->clut = 0;
        mesh->flags = 0;
        mesh->tpage_abr = 0;
        mesh->rotation[0] = 0;
        mesh->rotation[1] = 0;
        mesh->rotation[2] = 0;
        mesh->frame_entry = NULL;
        mesh->frame_index = 0;
        mesh->frame_ticks = 0;
        mesh->depth_bias = 10;
        mesh->color.word = COLOR_NEUTRAL;
        mesh->mesh_index = mesh_index;
    }
}
