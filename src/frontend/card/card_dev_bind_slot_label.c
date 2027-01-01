#include "frontend/card/server_menu.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "engine/text.h"

/* Puts card_dev_slot_panel_label_message into the panel's label. */
void card_dev_bind_slot_label(CardDevMenu4 *panel) {
    card_server_decode_fullwidth_text(panel->prefix.heading_glyphs, &card_dev_slot_panel_label_message,
                                      CARD_TEXT_NORMAL);
}
