#include "shared/object_node.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/phase_body.h"
#include "dungeon/actor/action_control_dispatch_g00352.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "dungeon/actor/depth_strip_projection_g00337.h"


#include "dungeon/data.h"

/* Loads the given resource package if needed and creates the circular segment object, set up for the top floor or the
 * second tower. */
void create_circular_segment_object(s16 new_state) {
    s8 *state;
    s32 mode;
    ObjectPhaseBody *obj_state;
    SpriteFrameState *color;
    SpriteFrameState *scale;
    ObjectNodeHeader *obj;

    state = &loaded_resource_package_index;
    if (*state != new_state) {
        load_indexed_resource_package(new_state);
        *state = new_state;
    }
    obj = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (obj != NULL) {
        obj->update_callback = &advance_object_phase_counters;
        register_node(obj, &draw_background_cylinder);
        obj->sprite->source = circular_segment_sprite_source;
        color = obj->sprite;
        color->color.c.r = color->color.c.g = color->color.c.b = 0xE0;
        scale = obj->sprite;
        scale->scale_x = scale->scale_y = ONE;
        obj->position->x.w.i = 0;
        obj->position->y.w.i = 0;
        obj->position->z.w.i = 0x4000;
        mode = GAME_STATE->dungeon_mode_state;
        obj_state = NODE_BODY(obj);
        if (mode == DUNGEON_MODE_STORY) {
            if (current_dungeon_floor == DUNGEON_TOP_FLOOR) {
                obj_state->state = 1;
                return;
            }
        } else if (mode == DUNGEON_MODE_SECOND_TOWER) {
            obj_state->state = 2;
        }
    }
}
