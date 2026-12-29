#include "shared/sprite_part_command.h"
#include "common.h"
#include "engine/graphics.h"
#include "engine/effect/cd_sequence.h"

enum { SHADED_LINE_TEMPLATE_COUNT = 16 };


/* Initializes 16 records with template values and sets each v0 byte to its index times 16. */
void init_shaded_line_sprite_templates(void)
{
    s32 record_index;
    SpritePartCommand *template;

    template = shaded_line_render_templates;
    record_index = 0;
    while (record_index < SHADED_LINE_TEMPLATE_COUNT) {
        template->flags = (SPRITE_PART_LAST | SPRITE_PART_OTHER_PAGE);
        template->code = GPU_POLY_FT4;
        template->offset_x = 0;
        template->offset_y = 0;
        template->tpage = 0xE;
        template->clut = CLUT_ID(0, 450);
        template->data.texture.u0 = 0;
        template->data.texture.v0 = record_index << 4;
        template->data.texture.width = 0xFC;
        template->data.texture.height = CUE_TEXT_ROWS;
        record_index++;
        template++;
    }
}
