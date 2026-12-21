#include "shared/object_node.h"
#include "shared/game_state.h"
#include "dungeon/menu.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "engine/node.h"
#include "dungeon/menu_callbacks_api.h"





struct ConfigWord { s32 value; };



/* Create and initialize the type 0x12 object if it is not already active. */
void create_viewport_transition_object(void) {
    ObjectNodeHeader *object;

    if (!(dungeon_floor_flags & 0x80)) {
        object = allocate_flagged_object_node(0x12);
        if (object != NULL) {
            u16 field_value;
            u16 field_z;
            InactiveTypeTwelveObjectBody *object_state;
            ObjectPosition *child;
            s32 color;
            s32 config_word;
            s32 config_word2;
            s32 flags;
            SpriteFrameState *render_data;

            object->update_callback = update_viewport_transition;
            register_node(object, build_transformed_sprite_quads);

            child = object->position;
            child->z.w.i = -1;
            render_data = object->sprite;
            render_data->flags = 0xC;
            render_data->source = viewport_transition_sprite_source;
            render_data->scale_y = 0;
            render_data->scale_x = 0;
            object_state = NODE_BODY(object);
            object_state->target_scale = GAME_STATE->map_view.scale;
            field_value = GAME_STATE->map_view.center_x;
            child->x.w.i = field_value;
            object_state->target_center_x = field_value;
            field_z = GAME_STATE->map_view.center_y;
            child->y.w.i = field_z;
            object_state->target_center_y = field_z;
            object_state->state = 0x10;
            object_state->frames_left = 8;
            color = 0x808080;
            render_data->color.word = color;
            config_word = ((struct ConfigWord *)&GAME_STATE->map_view)->value;
            render_data->angle_y = 0;
            render_data->angle_x = 0;
            render_data->angle_y = 0;
            render_data->angle_x = 0;
            /* BYTES: Halfword stores change the viewport setup (B20-140a, B20-140b). */
            *(s32 *)&object_state->view_x = config_word;
            /* BYTES: Halfword stores change the viewport setup (B20-141a, B20-141b). */
            *(s32 *)&object_state->target_x = config_word;
            config_word2 = ((struct ConfigWord *)&GAME_STATE->map_view.rect[2])->value;
            /* BYTES: Halfword stores change the viewport setup (B20-142a, B20-142b). */
            *(s32 *)&object_state->view_width = config_word2;
            /* BYTES: Halfword stores change the viewport setup (B20-143a, B20-143b). */
            *(s32 *)&object_state->target_width = config_word2;
            flags = dungeon_floor_flags;
            object_state->frames_left = 4;
            object_state->unk_18 = 0;
            dungeon_floor_flags = flags | 0x80;
        }
    }
}
