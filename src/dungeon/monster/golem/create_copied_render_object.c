#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "engine/node/allocation.h"
#include "engine/node.h"

#include "engine/scene.h"
/* Create a render object, copy its source state, and apply queried position offsets. */
s32 create_copied_render_object(GolemActionWork *owner, ObjectPosition *source_state, SpriteFrameState *render_data) {
    GteOffset offsets;
    ObjectNodeHeader *object;
    ObjectNodeHeader *owner_node;
    ObjectPosition *state;
    SpriteFrameState *primitive;
    CopiedRenderObjectBody *context;

    owner_node = NODE_HEADER(owner);
    object = allocate_list_node(0x312, &owner_node->next);
    if (object != 0) {
        object->update_callback = update_copied_render_object;
        register_node(object, project_sprite_chain);

        context = NODE_BODY(object);
        context->source_state = source_state;
        context->render_data = render_data;

        primitive = object->sprite;
        primitive->animation_resource = render_data->animation_resource;
        primitive->color.c.b = 0x80;
        primitive->color.c.g = 0x80;
        primitive->color.c.r = 0x80;
        primitive->scale_y = 0x1000;
        primitive->scale_x = 0x1000;
        primitive->flags |= 0xC;
        primitive->tpage_abr |= 0x20;
        select_sprite_entry(primitive, 0x38, 0);

        {
            state = object->position;
            *state = *source_state;
            offsets.distance[2] = 0;
            offsets.distance[1] = 0;
            offsets.distance[0] = 0;
            if (resolve_record_orientation_or_fallback(render_data->source, render_data,
                              &offsets.orientation, 0) != 0) {
                state->x.w.i += offsets.distance[0];
                state->y.w.i += offsets.distance[1];
                state->z.w.i += offsets.distance[2];
            }
        }
        return (s32)object;
    }
    return 0;
}
