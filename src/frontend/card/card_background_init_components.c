#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Process four embedded components, then the containing object. */
void card_background_init_components(CardBackgroundBody *background) {
    card_background_init_prims(&background->first_packets.commands.fan);
    card_background_init_overlay_prims(&background->alternate_packets.commands.fan);
    card_background_init_selected_prims(&background->selected_packets.commands.fan);
    card_background_build_draw_packets(background->shared_packets);
    card_background_layout_entries(background);
}
