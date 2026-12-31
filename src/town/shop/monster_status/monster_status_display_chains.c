/* Build and join monster status display chains. */
#include "town/shop/monster_status/monster_status_display_chains.h"
#include "town/shop.h"
#include "town/shop/state.h"
#include "engine/texture.h"

/* Link the 24 status parts in the configured draw order. */
ItemMenuPart *link_monster_status_main_entries(ItemMenuPart **nodes) {
    return build_reverse_indexed_chain(nodes, monster_status_chain_indices, TOWN_STATUS_PART_COUNT);
}

/* Chains the monster status display after its owner: the main entries first, then the display entries. */
void join_monster_status_display_chains(ItemMenuPart *owner, ItemMenuPart **parts) {
    ItemMenuPart *tail;

    tail = link_monster_status_main_entries(parts);
    owner->next = tail;
    if (tail->next != NULL) {
        do {
            tail = tail->next;
        } while (tail->next != NULL);
    }
    tail->next = link_monster_status_display_entries(parts);
}

/* Joins the monster status display chains and sets up its parts, using another setup when slot_index is nonzero. */
void build_monster_status_display(ShopFirstCallbackObject *status) {
    join_monster_status_display_chains(&status->display, status->parts);
    if (status->slot_index != CACHED_STATUS_PLAYER_SLOT) {
        init_monster_display_entry(status->actor, status->parts,
                                   status->texture);
        return;
    }
    init_display_entry(status->actor, status->parts, status->texture);
}
