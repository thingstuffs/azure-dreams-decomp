#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"



/* Creates an object at the given position and configures its color and rendering. */
void create_colored_object_at_position(s32 color, s32 x, s32 y, s32 z) {
    SpriteFrameState *render_data;
    ObjectNodeHeader *object;
    void *resource_word;

    object = func_800373DC(0x136);
    if (object != NULL) {
        object->update_callback = D_8052F210;
        func_8003BC18(object, score_sprite_draw_callback_address);
        render_data = object->sprite;
        object->position->x.v = x;
        object->position->y.v = y;
        object->position->z.v = z;
        render_data->scale_y = 0x1000;
        render_data->scale_x = 0x1000;
        render_data->frame_entry = colored_object_sprite_frames;
        resource_word = colored_object_sprite_frames_source_alias[0];
        render_data->frame_index = 0;
        render_data->frame_ticks = 0;
        render_data->color.word = color;
        render_data->source = resource_word;
        if (color == 0x808080) {
            render_data->flags = render_data->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        } else if (color == 0xF0F0F0) {
            render_data->tpage_abr = 0x60;
            object->position->velocity_z.v = 0xFFF00000;
            render_data->flags = render_data->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        }
    }
}
