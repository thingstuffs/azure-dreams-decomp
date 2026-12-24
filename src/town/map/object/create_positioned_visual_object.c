#include "shared/entity.h"
#include "modules/town_map_props.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/vector.h"
#include "town/map/object.h"
#include "slus.h"

/* Creates an object at the supplied position and initializes its visual properties. */
struct ObjectNodeHeader *create_positioned_visual_object(const s32 *source_pos, void (*update)(), s32 angle, s32 mesh_index) {
    ObjectNodeHeader *object;
    SpriteFrameState *visual;
    ObjectPosition *position;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        register_node(object, draw_linked_lit_meshes);
        visual = object->sprite;
        object->update_callback = update;
        visual->angle_z = angle;
        visual->scale_x = ONE;
        visual->scale_y = ONE;
        visual->offset_x = 0x1000;
        visual->color.word = COLOR_NEUTRAL;
        visual->source = mesh_index;
        position = object->position;
        position->x.v = source_pos[0];
        position->y.v = source_pos[1];
        position->z.v = source_pos[2];
    }
    return object;
}
