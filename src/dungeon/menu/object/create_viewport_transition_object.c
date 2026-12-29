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
            u16 center_x;
            u16 center_y;
            MapViewportTransition *transition;
            ObjectPosition *position;
            s32 config_word;
            SpriteFrameState *sprite;

            object->update_callback = update_viewport_transition;
            register_node(object, build_transformed_sprite_quads);

            position = object->position;
            position->z.w.i = -1;
            sprite = object->sprite;
            sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->source = viewport_transition_sprite_source;
            sprite->scale_x = sprite->scale_y = 0;
            transition = NODE_BODY(object);
            transition->target_scale = GAME_STATE->map_view.scale;
            center_x = GAME_STATE->map_view.center_x;
            position->x.w.i = center_x;
            transition->target_center_x = center_x;
            center_y = GAME_STATE->map_view.center_y;
            position->y.w.i = center_y;
            transition->target_center_y = center_y;
            transition->state = 0x10;
            transition->frames_left = 8;
            sprite->color.word = COLOR_NEUTRAL;
            /* BYTES: The two words are read through the address of the member; as plain members they change the registers. */
            config_word = (&GAME_STATE->map_view.corner)->word;
            /* The transition resets both angles twice. */
            sprite->angle_x = sprite->angle_y = 0;
            sprite->angle_x = sprite->angle_y = 0;
            /* BYTES: Halfword stores change the viewport setup. */
            *(s32 *)&transition->view_x = config_word;
            /* BYTES: Halfword stores change the viewport setup. */
            *(s32 *)&transition->target_x = config_word;
            config_word = (&GAME_STATE->map_view.size)->word;
            /* BYTES: Halfword stores change the viewport setup. */
            *(s32 *)&transition->view_width = config_word;
            /* BYTES: Halfword stores change the viewport setup. */
            *(s32 *)&transition->target_width = config_word;
            transition->frames_left = 4;
            transition->unk_18 = 0;
            dungeon_floor_flags |= FLOOR_MAP_VIEW_CREATED;
        }
    }
}
