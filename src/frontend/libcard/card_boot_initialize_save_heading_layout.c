#include "common.h"
#include "frontend/libcard/save_heading.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Format the save heading and position the title, left and right graphics and highlight. */
void card_boot_initialize_save_heading_layout(CardHeadingDrawState *heading) {
    format_save_heading_text(heading);
    func_80027080(&heading->highlight_packets, 0x36, 0x10);
    card_boot_bind_save_heading(heading);
    heading->links[SAVE_HEADING_TITLE]->position->x = 0x8E;
    heading->links[SAVE_HEADING_TITLE]->position->y = 0x82;
    heading->links[SAVE_HEADING_LEFT]->position->x = 9;
    heading->links[SAVE_HEADING_LEFT]->position->y = 0xA;
    heading->links[SAVE_HEADING_RIGHT]->position->x = 0x42;
    heading->links[SAVE_HEADING_RIGHT]->position->y = 0xA;
    heading->links[SAVE_HEADING_HIGHLIGHT]->position->x = 0x24;
    heading->links[SAVE_HEADING_HIGHLIGHT]->position->y = 0xA;
}
