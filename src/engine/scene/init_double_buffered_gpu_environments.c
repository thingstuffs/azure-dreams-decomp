#include "common.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"

/* The second context is imported at its eight-byte clip rectangle. */
typedef struct { s16 x, y, w, h; } EnvironmentRect;
extern EnvironmentRect lower_draw_context;
#include "slus/data.h"

/* Initialise double-buffered draw/display environments for a 320x224 screen with background clearing. */
void init_double_buffered_gpu_environments(void)
{
    GpuContext *env_base = upper_draw_context;
    GpuContext *lower = (GpuContext *)&lower_draw_context;
    s32 origin = 0;
    s32 draw_height = 0xE0;
    s32 disp_height = 0xF0;

    SetDefDrawEnv(&env_base[0].draw, origin, origin, 0x140, draw_height);
    SetDefDrawEnv(&lower->draw, origin, draw_height, 0x140, draw_height);
    SetDefDispEnv(&env_base[0].disp, origin, draw_height, 0x140, disp_height);
    SetDefDispEnv(&lower->disp, origin, origin, 0x140, disp_height);

    env_base[1].disp.screen.y = 0xC;
    env_base[0].disp.screen.y = 0xC;
    env_base[1].disp.screen.h = draw_height;
    env_base[0].disp.screen.h = draw_height;

    /* Enable clearing and set the adjacent RGB bytes to zero in one store. */
    lower_background_flag[0] = 1;
    /* BYTES: Clearing the three channels separately changes the draw environment setup (B20-187a, B20-187b). */
    *(s32 *)&env_base[0].draw.isbg = 1;
}
