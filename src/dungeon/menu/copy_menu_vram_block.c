#include "common.h"
#include "dungeon/menu.h"
#include "sdk/libgpu.h"

/* Restore the HP background by copying 28x16 from (448, 456) to (450, 412) in VRAM. */
void copy_menu_vram_block(void) {
    RECT copy = { 448, 456, 28, 16 };

    MoveImage(&copy, 450, 412);
}
