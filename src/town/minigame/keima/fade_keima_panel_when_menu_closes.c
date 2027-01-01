#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "town/minigame/object.h"
#include "town/minigame/position.h"
#include "town/minigame/keima.h"

/* Waits for the Keima menu's close flag, then dims the panel by eight per color channel each tick and removes it
 * when nearly black. */
void fade_keima_panel_when_menu_closes(MenuLineBody *fade) {
    KeimaSelectionMenu *menu;

    menu = fade->owner;

    switch (fade->state) {
    case KEIMA_PANEL_WAIT_CLOSE:
        if (menu->flags & -KEIMA_MENU_DISMISS) {
            fade->state++;
        }
        break;

    case KEIMA_PANEL_DIM:
        fade->panel.color += 0xFFF7F7F8U;
        if (fade->panel.color <= 0x80808) {
            NODE_MARK_REMOVE(fade);
        }
        break;
    }
}
