#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/effect.h"
struct Entry;

s32 register_node(); /* Unprototyped: two, three or four arguments; retail reads only the node and draw key. */           /* extern */

/* Create an object with the supplied position and render settings, and clear its status flag. */
void *create_status_linked_render_effect(ObjectPosition *source_pos, s32 render_param, s16 initial_state, s8 *status) {
    ObjectNodeHeader *object;
    StatusLinkedRenderBody *body;
    SpriteFrameState *render_data;
    ObjectPosition *position;

    object = (ObjectNodeHeader *)allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = &retire_effect_when_status_set;
        register_node(object, &render_actor_sprite_chain);
        position = object->position;
        position->x.w.i = (u16) ((u16)source_pos->x.w.i);
        position->y.w.i = (u16) ((u16)source_pos->y.w.i);
        position->z.w.i = (u16) ((u16)source_pos->z.w.i);
        render_data = object->sprite;
        render_data->source = render_param;
        render_data->color.word = 0x808080;
        render_data->scale_y = 0x1000;
        render_data->scale_x = 0x1000;
        body = NODE_BODY(object);
        body->initial_state = initial_state;
        body->status = status;
        *status = 0;
    }
    return object;
}
