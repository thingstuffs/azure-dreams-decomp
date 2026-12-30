#include "engine/graphics/sprite_animation.h"
#include "shared/entity.h"
#include "town/map/yorozu_props.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "town/map/object.h"

/* Create a sprite at the supplied position with the given update, neutral color, unit scale and frame zero. */
struct ObjectNodeHeader *create_town_prop_graphic_object(const ObjectPosition *position, void (*update)(),
                                                         struct SpriteSourceEntry *frames) {
    SpriteFrameState *render_data;
    ObjectNodeHeader *object;
    ObjectPosition *object_pos;

    object = alloc_flagged_object_node(NODE_WITH_ANIMATION | 0x20);
    if (object != NULL) {
        register_node(object, project_sprite_chain);
        render_data = object->sprite;
        object_pos = object->position;
        object->update_callback = update;
        object_pos->x.v = position->x.v;
        object_pos->y.v = position->y.v;
        object_pos->z.v = position->z.v;
        render_data->color.word = COLOR_NEUTRAL;
        render_data->scale_x = render_data->scale_y = ONE;
        select_record_entry_and_value(render_data, frames, 0);
    }
    return object;
}
