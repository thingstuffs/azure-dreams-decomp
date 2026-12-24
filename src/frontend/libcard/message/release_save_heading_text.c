#include "frontend/libcard/save_heading.h"
#include "common.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/* Passes the referenced panel entry to noop_release_notification. */
void release_save_heading_text(CardHeadingDrawState *heading) {
    noop_release_notification(heading->links[SAVE_HEADING_TITLE]->draw_commands);
}
