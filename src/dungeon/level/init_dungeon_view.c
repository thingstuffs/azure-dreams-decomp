#include "dungeon/level/init_dungeon_view.h"
#include "dungeon/level.h"
#include "shared/gpu_packets.h"


/* Initializes dungeon projection, lighting, draw colors, screen clipping, and the default monster
   spawn table. */
void init_dungeon_view(void) {
    GameWork *render_data = &g_game_work;
    GameView *render_state = &render_data->view;
    void *light_matrix;

    render_state->projection_distance = 0x200;
    SetGeomScreen(0x200);

    render_state->far_color_r = 0;
    render_state->far_color_g = 0;
    render_state->far_color_b = 0;
    SetFarColor(0, 0, 0);

    render_state->color_matrix.m[0][0] = 0x200;
    render_state->color_matrix.m[1][0] = 0x200;
    render_state->color_matrix.m[2][0] = 0x200;
    render_state->color_matrix.m[0][1] = -0x100;
    render_state->color_matrix.m[1][1] = -0x100;
    render_state->color_matrix.m[2][1] = -0x100;
    render_state->color_matrix.m[0][2] = 0;
    render_state->color_matrix.m[1][2] = 0;
    render_state->color_matrix.m[2][2] = 0;
    SetColorMatrix(&render_data->view.color_matrix);

    light_matrix = &render_data->view.light_matrix;
    set_light_vectors(render_state, -0x800, 0x800);
    SetLightMatrix(light_matrix);

    render_state->fog_far = 0x1000;
    SetFogFar(0x1000, render_state->projection_distance);
    SetBackColor(0xA0, 0xA0, 0xA0);

    upper_draw_context[0].draw.r0 = 0;
    upper_draw_context[0].draw.g0 = 0;
    upper_draw_context[0].draw.b0 = 0;
    (&upper_draw_context[1].draw)->r0 = 0;
    (&upper_draw_context[1].draw)->g0 = 0;
    (&upper_draw_context[1].draw)->b0 = 0;
    SetGeomOffset(0xA0, 0x78);

    render_data->view.clip_x = -0xBC;
    render_data->view.clip_y = -0x88;
    render_data->view.clip_width = 0x172;
    render_data->view.clip_height = 0x19A;
    g_dungeon_status.monster_spawn_table = monster_spawn_records;
}
