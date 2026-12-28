#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/position_views.h"
#include "engine/node.h"
#include "town/system.h"


void D_80023E64(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#include "town/data.h"

/* Creates a semi-transparent sprite object at screen position (240, 172) that keeps user_data. */
void create_fixed_translucent_sprite(s32 user_data) {
    ObjectNodeHeader *object;
    SpriteFrameState *render_state;
    TownUserDataBody *instance_data;
    s32 color;

    object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE | NODE_SPRITE_4);
    if (object != NULL) {
        object->update_callback = D_80023E64;
        instance_data = NODE_BODY(object);
        register_node(object, draw_linked_sprites);
        render_state = object->sprite;
        instance_data->user_data = user_data;
        object->position->x.w.i = 0xF0;
        object->position->y.w.i = 0xAC;
        object->position->z.w.i = 0;
        render_state->scale_x = render_state->scale_y = ONE;
        render_state->depth_bias = 0x10;
        render_state->source = &user_data_object_sprite_source;
        render_state->frame_index = 0;
        render_state->frame_ticks = 0;
        color = COLOR_NEUTRAL;
        render_state->color.word = color;
        render_state->flags = render_state->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    }
}
