#include "common.h"
#include "frontend/libcard/save_heading.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Format the save heading and position the title, left and right graphics and highlight. */
void card_boot_initialize_save_heading_layout(CardHeadingDrawState *heading) {
    format_save_heading_text(heading);
    card_boot_set_centered_rectangle_c(&heading->highlight_packets, 54, 16);
    card_boot_bind_save_heading(heading);
    heading->links[SAVE_HEADING_TITLE]->position->x = 142;
    heading->links[SAVE_HEADING_TITLE]->position->y = 130;
    heading->links[SAVE_HEADING_LEFT]->position->x = 9;
    heading->links[SAVE_HEADING_LEFT]->position->y = 10;
    heading->links[SAVE_HEADING_RIGHT]->position->x = 66;
    heading->links[SAVE_HEADING_RIGHT]->position->y = 10;
    heading->links[SAVE_HEADING_HIGHLIGHT]->position->x = 36;
    heading->links[SAVE_HEADING_HIGHLIGHT]->position->y = 10;
}
