#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame/state.h"
#include "shared/object_node.h"
#include "town/minigame/keima.h"
#include "town/minigame/object.h"

/* Mark the race betting text for removal when the menu closes if the text is in state zero. */
void remove_race_track_menu_text_on_close(TextGlyphBody *label) {
    KeimaSelectionMenu *menu = label->owner;

    if (label->state == 0 &&
        (menu->flags & KEIMA_MENU_DISMISS) != 0) {
        NODE_MARK_REMOVE(label);
    }
}
