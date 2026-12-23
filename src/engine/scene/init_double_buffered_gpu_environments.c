#include "common.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "slus/data.h"

/* Initialise double-buffered draw/display environments for a 320x224 screen with background clearing. */
void init_double_buffered_gpu_environments(void)
{
    s32 origin = 0;
    s32 draw_height = 0xE0;

    SetDefDrawEnv(&upper_draw_context[0].draw, origin, origin, 0x140, draw_height);
    SetDefDrawEnv(&upper_draw_context[1].draw, origin, draw_height, 0x140, draw_height);
    SetDefDispEnv(&upper_draw_context[0].disp, origin, draw_height, 0x140, 0xF0);
    SetDefDispEnv(&upper_draw_context[1].disp, origin, origin, 0x140, 0xF0);

    upper_draw_context[0].disp.screen.y = upper_draw_context[1].disp.screen.y = 0xC;
    upper_draw_context[0].disp.screen.h = upper_draw_context[1].disp.screen.h = draw_height;

    /* Enable clearing and set the adjacent RGB bytes to zero in one store. */
    /* BYTES: Clearing the three channels separately changes the draw environment setup. */
    *(s32 *)&upper_draw_context[0].draw.isbg = *(s32 *)&upper_draw_context[1].draw.isbg = 1;
}
