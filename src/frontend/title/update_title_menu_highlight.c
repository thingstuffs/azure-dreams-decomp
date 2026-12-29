#include "common.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"
#include "frontend/card.h"

/* Keeps the bar of the title menu behind the chosen item and removes it with the menu. */
void update_title_menu_highlight(MenuLineBody *body)
{
    TitleMenuBody *owner = body->owner;

    if (owner->state == TITLE_CHOOSE) {
        body->panel.flags &= ~MENU_LINE_HIDDEN;
    }
    if (body->state == 0) {
        body->panel.y = (owner->selected_item * 0x10) + 0xA0;
        if (owner->flags & TITLE_REMOVE_CHILDREN) {
            NODE_MARK_REMOVE(body);
        }
    }
}
