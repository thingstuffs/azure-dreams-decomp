#include "common.h"
#include "sdk/libgpu.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/kewne.h"
#include "engine/node.h"
#include "dungeon/data.h"

   /* arg0 in create_three_trail_objects */

   /* ((S_80174910_6 *)arg0)->unk_08 in create_three_trail_objects */

typedef struct S_80174910_4 {
    u8 pad_00[0x6];
    u16 unk_06;
} S_80174910_4;

/* Creates three linked objects and initializes their shared palette data. */
void create_three_trail_objects(ObjectNodeHeader *source, s16 *source_facing) {
    u16 palette_rect[4];                                    /* compiler-managed */
    s16 next_palette_x;
    s32 object_index;
    u16 first_component;
    u16 second_component;
    u16 third_component;
    u16 clut_id;
    u8 entry_flags;
    u8 *texture_entry;
    ObjectNodeHeader *object;
    SpriteTrailHistory *object_data;
    SpriteFrameState *scale_state;
    SpriteFrameState *render_state;
    void *object_callback;

    object_index = 0;
    object_callback = &update_effect_fade_and_history;
    do {
        object = allocate_list_node(0x12, &source->next);
        if (object != NULL) {
            object_data = NODE_BODY(object);
            object->update_callback = object_callback;
            object_data->source_sprite = source->sprite;
            object_data->source_position = source->position;
            first_component = source->position->x.w.i;
            object_data->x_history[2] = first_component;
            object_data->x_history[1] = first_component;
            object_data->x_history[0] = first_component;
            second_component = source->position->y.w.i;
            object_data->y_history[2] = second_component;
            object_data->y_history[1] = second_component;
            object_data->y_history[0] = second_component;
            third_component = source->position->z.w.i;
            object_data->source_facing = source_facing;
            object_data->delay = object_index;
            object_data->z_history[2] = third_component;
            object_data->z_history[1] = third_component;
            object_data->z_history[0] = third_component;
            scale_state = object->sprite;
            scale_state->scale_y = 0x1000;
            scale_state->scale_x = 0x1000;
            register_node(object, project_sprite_chain);
            if (object_index == 0) {
                texture_entry = source->sprite->source;
                do {
                    entry_flags = *texture_entry;
                    texture_entry += 0xC;
                    if (!(entry_flags & 0x20)) {
                        texture_entry -= 0xC;
                        break;
                    }
                } while (1);
                clut_id = ((S_80174910_4 *)texture_entry)->unk_06;
                palette_rect[3] = 1;
                palette_rect[2] = 0x10;
                palette_rect[0] = 0;
                palette_rect[1] = (s16) ((u32) (((clut_id & 0xFFC0) - 0x40) & 0xFFFF) >> 6);
                do {
                    LoadImage(palette_rect, kewne_palette_colors);
                    next_palette_x = palette_rect[0] + 0x10;
                    palette_rect[0] = next_palette_x;
                } while (next_palette_x < 0x100);
            }
            render_state = object->sprite;
            render_state->clut = (u16) (render_state->clut - 0x40);
            object->sprite->tpage_abr = 0x20;
        }
        object_index += 1;
    } while (object_index < 3);
}

/* The external palette symbol lets the compiler keep its upper half in s3 and
   form the complete call argument in the original delay slot. */
