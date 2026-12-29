#include "frontend/card/server_menu.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"


/* Pass the label's draw commands from entry 3 to func_80051FBC. */
void card_sme_release_entry_text(CardDevMenu4 *panel) {
    func_80051FBC(panel->entries[3]->display.draw_commands);
}
