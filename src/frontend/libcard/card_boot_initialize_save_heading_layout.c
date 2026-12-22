#include "common.h"
#include "frontend/libcard/save_heading.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Initializes the object and positions its four components. */
void card_boot_initialize_save_heading_layout(CardHeadingDrawState *heading) {
    format_save_heading_text(heading);
    func_80027080(&heading->highlight_packets, 0x36, 0x10);
    card_boot_bind_save_heading(heading);
    heading->links[SAVE_HEADING_TITLE]->block->fields.x = 0x8E;
    heading->links[SAVE_HEADING_TITLE]->block->fields.y = 0x82;
    heading->links[SAVE_HEADING_LEFT]->block->fields.x = 9;
    heading->links[SAVE_HEADING_LEFT]->block->fields.y = 0xA;
    heading->links[SAVE_HEADING_RIGHT]->block->fields.x = 0x42;
    heading->links[SAVE_HEADING_RIGHT]->block->fields.y = 0xA;
    heading->links[SAVE_HEADING_VALUE]->block->fields.x = 0x24;
    heading->links[SAVE_HEADING_VALUE]->block->fields.y = 0xA;
}
