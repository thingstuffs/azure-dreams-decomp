#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Prepares the card background's first, alternate, selected and shared drawing packets, then lays out its entries. */
void card_background_init_components(CardBackgroundBody *background) {
    card_background_init_prims(background->base_fan_packets);
    card_background_init_overlay_prims(background->alternate_packets);
    card_background_init_selected_prims(background->selected_packets);
    card_background_build_draw_packets(background->shared_packets);
    card_background_layout_entries(background);
}
