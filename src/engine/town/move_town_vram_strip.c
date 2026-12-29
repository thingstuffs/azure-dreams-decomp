#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"
#include "engine/texture/sprite_part_list.h"
#include "engine/text.h"

/* Copy 16 VRAM words from x=144 to x=0 on row 498. */
void move_town_vram_strip(void) {
    move_vram_rect(0x90, GLYPH_CLUT_ROW, PALETTE_COLORS, 1, 0, GLYPH_CLUT_ROW);
}
