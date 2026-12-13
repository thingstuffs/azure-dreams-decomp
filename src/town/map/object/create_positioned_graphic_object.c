#include "engine/graphics/sprite_animation.h"
#include "shared/entity.h"
#include "modules/town_map_props.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "town/map/object.h"

/* Creates an object at the given position and initializes its graphics. */
struct ObjectNodeHeader *create_town_prop_graphic_object(TownPropPosition *position, void (*update)(), struct SpriteSourceEntry *frames) {
    SpriteFrameState *render_data;
    ObjectNodeHeader *object;
    ObjectPosition *object_pos;

    object = allocate_flagged_object_node(0x132);
    if (object != 0) {
        register_node(object, project_sprite_chain);
        render_data = object->sprite;
        object_pos = object->position;
        object->update_callback = update;
        object_pos->x.v = (s32) position->unk_00;
        object_pos->y.v = (s32) position->unk_04;
        object_pos->z.v = (s32) position->z;
        render_data->color.word = 0x808080;
        render_data->scale_y = 0x1000;
        render_data->scale_x = 0x1000;
        select_record_entry_and_value(render_data, frames, 0);
    }
    return object;
}
