#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "town/minigame/object.h"
#include "town/minigame/position.h"
#include "town/minigame/keima.h"

/* Waits for the linked object flag, then dims the color and sets completion flags. */
void fade_linked_object_color(SceneTileObject *fade) {
    KeimaSelectionMenu *menu;
    s32 color;

    menu = fade->linked;

    switch (fade->state) {
    case 0:
        if (menu->flags & -32768) {
            fade->state++;
        }
        break;

    case 1:
        fade->panel.color += 0xFFF7F7F8U;
        if (fade->panel.color <= 0x80808) {
            NODE_MARK_REMOVE(fade);
        }
        break;
    }

}
