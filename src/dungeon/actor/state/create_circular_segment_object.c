#include "shared/object_node.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/phase_body.h"
#include "dungeon/level/request_summit_movie_or_load_floor_module.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "dungeon/level/draw_background_cylinder.h"

#include "dungeon/data.h"

/* Load the package if needed and create the background cylinder. Use CYLINDER_SUMMIT_ROTATE
 * on the story summit, CYLINDER_SCROLL in the second tower and CYLINDER_ROTATE elsewhere. */
void create_circular_segment_object(s16 package_index) {
    s8 *loaded_index;
    s32 mode;
    ObjectPhaseBody *obj_state;
    SpriteFrameState *color_sprite;
    SpriteFrameState *scale_sprite;
    ObjectNodeHeader *obj;

    loaded_index = &loaded_resource_package_index;
    if (*loaded_index != package_index) {
        load_indexed_resource_package(package_index);
        *loaded_index = package_index;
    }
    obj = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (obj != NULL) {
        obj->update_callback = &update_object_phase_counters;
        register_node(obj, &draw_background_cylinder);
        obj->sprite->source = circular_segment_sprite_source;
        color_sprite = obj->sprite;
        color_sprite->color.c.r = color_sprite->color.c.g = color_sprite->color.c.b = 0xE0;
        scale_sprite = obj->sprite;
        scale_sprite->scale_x = scale_sprite->scale_y = ONE;
        obj->position->x.w.i = 0;
        obj->position->y.w.i = 0;
        obj->position->z.w.i = 0x4000;
        mode = GAME_STATE->dungeon_mode_state;
        obj_state = NODE_BODY(obj);
        if (mode == DUNGEON_MODE_STORY) {
            if (current_dungeon_floor == DUNGEON_TOP_FLOOR) {
                obj_state->state = CYLINDER_SUMMIT_ROTATE;
                return;
            }
        } else if (mode == DUNGEON_MODE_SECOND_TOWER) {
            obj_state->state = CYLINDER_SCROLL;
        }
    }
}
