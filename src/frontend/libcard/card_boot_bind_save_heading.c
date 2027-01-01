#include "common.h"
#include "shared/resident_resources.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard/save_heading.h"
#include "frontend/libcard.h"

/* Give the draw commands to the left, right, highlight and title parts of the save heading. */
void card_boot_bind_save_heading(CardHeadingDrawState *heading) {
    heading->links[SAVE_HEADING_LEFT]->handler = cached_selection_row_left_template;
    heading->links[SAVE_HEADING_RIGHT]->handler = cached_selection_row_middle_template;
    heading->links[SAVE_HEADING_HIGHLIGHT]->handler = &heading->highlight_packets;
    heading->links[SAVE_HEADING_TITLE]->handler = heading->heading_glyphs;
}
