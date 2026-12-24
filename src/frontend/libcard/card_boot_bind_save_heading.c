#include "common.h"
#include "shared/resident_resources.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard/save_heading.h"
#include "frontend/libcard.h"



/* Populate output pointers with shared data and embedded record addresses. */
void card_boot_bind_save_heading(CardHeadingDrawState *heading) {
    heading->links[SAVE_HEADING_LEFT]->draw_commands = cached_selection_row_left_template;
    heading->links[SAVE_HEADING_RIGHT]->draw_commands = cached_selection_row_middle_template;
    heading->links[SAVE_HEADING_VALUE]->draw_commands = &heading->highlight_packets;
    heading->links[SAVE_HEADING_TITLE]->draw_commands = heading->heading_text;
}
