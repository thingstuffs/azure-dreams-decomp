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
ObjectNodeHeader *create_copied_render_object(ActorRecord *owner, ObjectPosition *origin, SpriteFrameState *source_sprite) {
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
        context->source_state = origin;
        context->render_data = source_sprite;

        primitive = object->sprite;
        primitive->animation_resource = source_sprite->animation_resource;
        primitive->color.c.r = primitive->color.c.g = primitive->color.c.b = COLOR_NEUTRAL_LEVEL;
        primitive->scale_x = primitive->scale_y = ONE;
        primitive->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        primitive->tpage_abr |= BLEND_ADD;
        select_sprite_entry(primitive, 0x38, 0);

        state = object->position;
        *state = *origin;
        offsets.distance[0] = offsets.distance[1] = offsets.distance[2] = 0;
        if (resolve_record_orientation_or_fallback(source_sprite->source, source_sprite,
                          &offsets.orientation, 0) != 0) {
            state->x.w.i += offsets.distance[0];
            state->y.w.i += offsets.distance[1];
            state->z.w.i += offsets.distance[2];
        }
        return object;
    }
    return 0;
}
