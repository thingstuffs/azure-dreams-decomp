#include "common.h"
#include "dungeon/menu.h"
#include "sdk/libgpu.h"


/* Copy a fixed block of menu graphics within video memory. */
void copy_menu_vram_block(void) {
    RECT copy = { 448, 456, 28, 16 };

    MoveImage(&copy, 0x1C2, 0x19C);
}
