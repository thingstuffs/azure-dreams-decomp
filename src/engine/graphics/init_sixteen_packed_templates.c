#include "shared/sprite_part_command.h"
#include "common.h"
#include "engine/graphics.h"


/* Initializes 16 records with template values and sets each v0 byte to its index times 16. */
void init_shaded_line_sprite_templates(void)
{
    s32 record_index;
    SpritePartCommand *record;

    record = shaded_line_render_templates;
    record_index = 0;
    while (record_index < 16) {
        record->flags = (SPRITE_PART_LAST | SPRITE_PART_OTHER_PAGE);
        record->code = GPU_POLY_FT4;
        record->offset_x = 0;
        record->offset_y = 0;
        record->tpage = 0xE;
        record->clut = CLUT_ID(0, 450);
        record->data.texture.u0 = 0;
        record->data.texture.v0 = record_index << 4;
        record->data.texture.width = 0xFC;
        record->data.texture.height = 0x10;
        record_index++;
        record++;
    }
}
