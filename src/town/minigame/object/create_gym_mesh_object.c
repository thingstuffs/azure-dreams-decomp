#include "shared/object_node.h"
#include "slus.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/node.h"
#include "town/minigame/object.h"


/* Create a lit mesh at the supplied gym position and install its rotation callback. */
void create_gym_mesh_object(ObjectPosition *position, s32 mesh_index, void (*update)(), struct GymState *parent) {
    ObjectNodeHeader *object;
    GymMeshWork *work;
    LitMeshSprite *object_data;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        register_node(object, draw_linked_lit_meshes);
        *object->position = *position;
        object_data = (LitMeshSprite *)object->sprite;
        work = NODE_BODY(object);
        work->parent = parent;
        object->update_callback = update;
        object_data->scale[0] = ONE;
        object_data->scale[1] = ONE;
        object_data->scale[2] = ONE;
        object_data->clut = 0;
        object_data->flags = 0;
        object_data->tpage_abr = 0;
        object_data->rotation[0] = 0;
        object_data->rotation[1] = 0;
        object_data->rotation[2] = 0;
        object_data->frame_entry = 0;
        object_data->frame_index = 0;
        object_data->frame_ticks = 0;
        object_data->depth_bias = 0xA;
        object_data->color.word = COLOR_NEUTRAL;
        object_data->mesh_index = mesh_index;
    }
}
