#include "common.h"
#include "dungeon/menu.h"
#include "sdk/libgpu.h"


/* Copy the 28x16 label background from (476, 456) to the HUD at (450, 412). */
void copy_cached_hud_rectangle_to_fixed_position(void)
{
    RECT rectangle = { 476, 456, 28, 16 };
    MoveImage(&rectangle, 0x1C2, 0x19C);
}
