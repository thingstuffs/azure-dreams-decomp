#include "common.h"
#include "engine/menu.h"
#include "slus/display_commands.h"
#include "slus.h"

/* Fills the two outline commands (three-point lines, the second mirrored in x and y) for a rectangle and
 * returns the command after them. */
void *init_paired_packet_records(ColorCommand *line, const RECT *rect)
{
    u8 last_byte;
    void *records_end;

    line->color = 0x586868;
    line->code = GPU_LINE_F3;
    line->x = rect->x;
    line->y = rect->y;
    line->width = rect->w;
    line->height = rect->h;

    line++;

    line->color = 0x98B8B8;
    line->code = GPU_LINE_F3;
    line->x = rect->x;
    line->y = rect->y;
    line->width = rect->w;

    last_byte = rect->h;
    line->flags = DISPLAY_MIRROR_X | DISPLAY_MIRROR_Y;
    records_end = line + 1;
    line->height = last_byte;
    return records_end;
}

/* Build the pair of line packets that outline the rectangle. */
void initialize_packet_pair_from_record(ColorCommand *line, const RECT *rect)
{
    init_paired_packet_records(line, rect);
}
