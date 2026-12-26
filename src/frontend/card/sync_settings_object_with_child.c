#include "common.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"
#include "frontend/card.h"

/* Keeps the bar of the title menu behind the chosen item and removes it with the menu. */
void update_title_menu_highlight(MenuLineBody *body)
{
    TitleMenuBody *sub_object = body->owner;

    if (sub_object->state == TITLE_CHOOSE) {
        body->panel.flags &= ~MENU_LINE_HIDDEN;
    }
    if (body->state == 0) {
        body->panel.y = (sub_object->selected_item * 0x10) + 0xA0;
        if (sub_object->flags & 1) {
            NODE_MARK_REMOVE(body);
        }
    }
}
