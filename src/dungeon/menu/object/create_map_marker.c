#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/menu.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgte.h"
#include "dungeon/level/floor_flags.h"


/* Creates an object at transformed coordinates and initializes its rendering and state. */
void *create_map_marker(s16 x, s16 y, s32 initial_value, s32 update_param, s32 mode) {
    s32 alloc_flags;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    SpriteFrameState *render_data;
    MapMarkerRevealBody *state;
    SpriteQuadScratch *scratchpad;
    MapGrid *view_config;
    GameView *camera_config;

    alloc_flags = NODE_SPRITE;
    view_config = &g_game_work.map;
    camera_config = &g_game_work.view;
    scratchpad = SPRITE_SCRATCH;
    if (mode != 0) {
        alloc_flags = NODE_SPRITE | NODE_EVICTABLE;
    }
    object = allocate_flagged_object_node(alloc_flags);
    if (object != NULL) {
        position = object->position;
        object->update_callback = &update_map_marker_reveal;
        scratchpad->rotated[0].vector.vx = 0;
        scratchpad->rotated[0].vector.vy = 0;
        scratchpad->input.vx = scratchpad->input.vy = 0x1800;
        scratchpad->input.vz = 0;
        scratchpad->rotated[0].vector.vz = camera_config->camera_rotation.parts.viewAngle;
        RotMatrix(&SPRITE_SCRATCH->rotated[0].vector, &SPRITE_SCRATCH->matrix_D0);
        ScaleMatrix(&SPRITE_SCRATCH->matrix_D0, &SPRITE_SCRATCH->input);
        scratchpad->matrix_D0.t[0] = 0;
        scratchpad->matrix_D0.t[1] = 0;
        scratchpad->matrix_D0.t[2] = 0;
        SetRotMatrix(&SPRITE_SCRATCH->matrix_D0);
        SetTransMatrix(&SPRITE_SCRATCH->matrix_D0);
        scratchpad->vertices[0].vz = 0;
        scratchpad->vertices[0].vx = x - ((1 << view_config->shiftX) / 2);
        scratchpad->vertices[0].vy = y - ((1 << view_config->shiftY) / 2);
        RotTransPers(&SPRITE_SCRATCH->vertices[0], &scratchpad->projected_vertices[0].word,
                      &SPRITE_SCRATCH->depth_cue, &SPRITE_SCRATCH->gte_flag);
        position->x.w.i = scratchpad->projected_vertices[0].point.x;
        position->y.w.i = scratchpad->projected_vertices[0].point.y;
        render_data = object->sprite;
        render_data->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_data->source = map_marker_sprite_source;
        render_data->scale_x = render_data->scale_y = ONE * 2;
        state = NODE_BODY(object);
        state->ticks_left = 8;
        state->color.word = initial_value;
        state->floor_flags = update_param;
        state->marker_index = mode;
        if (mode == 0) {
            dungeon_floor_flags |= FLOOR_CAMERA_LOCKED;
        }
    }
    return object;
}
