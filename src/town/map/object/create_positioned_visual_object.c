#include "shared/entity.h"
#include "modules/town_map_props.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/vector.h"
#include "town/map/object.h"

/* Creates an object at the supplied position and initializes its visual properties. */
struct ObjectNodeHeader *create_positioned_visual_object(TownPropPosition *source_pos, void (*update)(), s32 angle, s32 mesh_index) {
    ObjectNodeHeader *object;
    SpriteFrameState *visual;
    ObjectPosition *position;

    object = allocate_flagged_object_node(0x136);
    if (object != NULL) {
        register_node(object, draw_linked_lit_meshes);
        visual = object->sprite;
        object->update_callback = update;
        visual->angle_z = (s16) angle;
        visual->scale_x = 0x1000;
        visual->scale_y = 0x1000;
        visual->offset_x = 0x1000;
        visual->color.word = 0x808080;
        visual->source = mesh_index;
        position = object->position;
        position->x.v = source_pos->unk_00;
        position->y.v = source_pos->unk_04;
        position->z.v = source_pos->z;
    }
    return object;
}
