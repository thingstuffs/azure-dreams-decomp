#include "frontend/libcard/save_heading.h"
#include "common.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/* Passes the heading title's text to noop_release_notification, which does nothing. */
void release_save_heading_text(CardHeadingDrawState *heading) {
    noop_release_notification(heading->links[SAVE_HEADING_TITLE]->handler);
}
