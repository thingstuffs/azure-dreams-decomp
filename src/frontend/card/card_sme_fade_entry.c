#include "frontend/card/server_menu.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "frontend/libcard/save_heading.h"

/* Pass the label's draw commands from entry 3 to card_server_noop_release_notification. */
void card_sme_release_entry_text(CardDevMenu4 *panel) {
    card_server_noop_release_notification(panel->prefix.entries[SAVE_HEADING_TITLE]->display.draw_commands);
}
