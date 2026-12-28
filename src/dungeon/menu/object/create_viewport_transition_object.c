#include "shared/object_node.h"
#include "shared/game_state.h"
#include "dungeon/menu.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "engine/node.h"
#include "dungeon/menu_callbacks_api.h"
#include "dungeon/level/floor_flags.h"





/* Unless FLOOR_MAP_VIEW_CREATED is set, create the map view node, at size zero with the saved scale and place as its
 * targets, and set that flag. */
void create_viewport_transition_object(void) {
    ObjectNodeHeader *object;

    if (!(dungeon_floor_flags & FLOOR_MAP_VIEW_CREATED)) {
        object = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (object != NULL) {
            u16 field_value;
            u16 field_z;
            InactiveTypeTwelveObjectBody *object_state;
            ObjectPosition *child;
            s32 color;
            s32 config_word;
            s32 flags;
            SpriteFrameState *render_data;

            object->update_callback = update_viewport_transition;
            register_node(object, build_transformed_sprite_quads);

            child = object->position;
            child->z.w.i = -1;
            render_data = object->sprite;
            render_data->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            render_data->source = viewport_transition_sprite_source;
            render_data->scale_x = render_data->scale_y = 0;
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
            color = COLOR_NEUTRAL;
            render_data->color.word = color;
            /* BYTES: The two words are read through the address of the member; as plain members they change the registers. */
            config_word = (&GAME_STATE->map_view.corner)->word;
            render_data->angle_y = 0;
            render_data->angle_x = 0;
            render_data->angle_y = 0;
            render_data->angle_x = 0;
            /* BYTES: Halfword stores change the viewport setup. */
            *(s32 *)&object_state->view_x = config_word;
            /* BYTES: Halfword stores change the viewport setup. */
            *(s32 *)&object_state->target_x = config_word;
            config_word = (&GAME_STATE->map_view.size)->word;
            /* BYTES: Halfword stores change the viewport setup. */
            *(s32 *)&object_state->view_width = config_word;
            /* BYTES: Halfword stores change the viewport setup. */
            *(s32 *)&object_state->target_width = config_word;
            flags = dungeon_floor_flags;
            object_state->frames_left = 4;
            object_state->unk_18 = 0;
            dungeon_floor_flags = flags | FLOOR_MAP_VIEW_CREATED;
        }
    }
}
