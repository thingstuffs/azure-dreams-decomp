#include "common.h"
#include "shared/sprite_part_command.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/effect.h"
struct Entry;

#include "engine/node/registration.h"

/* Create an object with the supplied position and render settings, and clear its status flag. */
struct ObjectNodeHeader *create_status_linked_render_effect(ObjectPosition *source_pos,
                                                            SpritePartCommand *sprite_source,
                                                            s16 vertex_y_offset, s8 *status) {
    ObjectNodeHeader *object;
    StatusLinkedRenderBody *body;
    SpriteFrameState *render_data;
    ObjectPosition *position;

    object = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = &retire_effect_when_status_set;
        register_node(object, &draw_status_linked_sprite_chain);
        position = object->position;
        position->x.w.i = source_pos->x.w.i;
        position->y.w.i = source_pos->y.w.i;
        position->z.w.i = source_pos->z.w.i;
        render_data = object->sprite;
        render_data->source = sprite_source;
        render_data->color.word = COLOR_NEUTRAL;
        render_data->scale_x = render_data->scale_y = ONE;
        body = NODE_BODY(object);
        body->vertex_y_offset = vertex_y_offset;
        body->status = status;
        *status = 0;
    }
    return object;
}
