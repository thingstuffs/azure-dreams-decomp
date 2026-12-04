#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/object_payload.h"
#include "shared/position_views.h"
#include "engine/node.h"
#include "town/system.h"


extern M2C_UNK D_80023E64;

extern M2C_UNK user_data_object_sprite_source;

typedef struct S_80956DA0_1 {
    u8 pad_00[0x4];
    s32 unk_04;
} S_80956DA0_1;

/* Creates an object with user data and initializes its position and rendering state. */
void create_user_data_object(s32 user_data) {
    ObjectNodeHeader *object;
    SpriteFrameState *render_state;
    S_80956DA0_1 *instance_data;
    s32 color;

    object = allocate_flagged_object_node(0x15);
    if (object != NULL) {
        object->update_callback = &D_80023E64;
        color = 0x800000;
        instance_data = NODE_BODY(object);
        register_node(object, draw_linked_sprites);
        render_state = object->sprite;
        instance_data->unk_04 = user_data;
        object->position->x.w.i = 0xF0;
        object->position->y.w.i = 0xAC;
        object->position->z.w.i = 0;
        render_state->scale_y = 0x1000;
        render_state->scale_x = 0x1000;
        render_state->depth_bias = 0x10;
        render_state->source = &user_data_object_sprite_source;
        render_state->frame_index = 0;
        render_state->frame_ticks = 0;
        color |= 0x8080;
        render_state->color.word = color;
        render_state->flags = (u16) (render_state->flags | 0xC);
    }
}
