/* Build and join monster status display chains. */
#include "town/shop/monster_status_display_chains_g00632.h"
#include "town/shop.h"
#include "town/shop/state.h"
#include "engine/texture.h"

/* Link the 24 status parts in the configured draw order. */
ItemMenuPart *link_monster_status_main_entries(ItemMenuPart **nodes) {
    return build_reverse_indexed_chain(nodes, monster_status_chain_indices, 24);
}

/* Stores the fetched chain and initializes its terminal link. */
void join_monster_status_display_chains(ItemMenuPart *owner, ItemMenuPart **parts) {
    ItemMenuPart *tail;

    tail = link_monster_status_main_entries(parts);
    owner->next = tail;
    if (tail->next != 0) {
        do {
            tail = tail->next;
        } while (tail->next != 0);
    }
    tail->next = link_monster_status_display_entries(parts);
}

/* Processes the object's embedded data, then selects a handler by its mode flag. */
void build_monster_status_display(ShopFirstCallbackObject *status) {
    join_monster_status_display_chains(&status->display, status->parts);
    if (status->slot_index != 0) {
        func_800B640C(status->actor, status->parts,
            status->texture);
        return;
    }
    initialize_display_entry(status->actor, status->parts, status->texture);
}
