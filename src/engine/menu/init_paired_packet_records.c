#include "common.h"
#include "engine/menu.h"
#include "slus/display_commands.h"

/* Fills the two outline commands (three-point lines, the second mirrored in x and y) for a rectangle and
 * returns the command after them. */
void *init_paired_packet_records(ColorCommand *line, const RECT *rect)
{
    line->color = 0x586868;
    line->code = 0x48;
    line->x = rect->x;
    line->y = rect->y;
    line->width = rect->w;
    line->height = rect->h;

    line++;

    line->color = 0x98B8B8;
    line->code = 0x48;
    line->x = rect->x;
    line->y = rect->y;
    line->width = rect->w;
    {
        u8 last_byte;
        void *records_end;

        last_byte = rect->h;
        line->flags = 3;
        records_end = line + 1;
        line->height = last_byte;
        return records_end;
    }
}
