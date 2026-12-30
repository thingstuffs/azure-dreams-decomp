#include "common.h"
#include "town/shop/monster_status/player_portrait_and_hp_bar.h"
#include "town/shop.h"
#include "town/shop/monster_status/monster_status_display_chains.h"


/* Fills in the status display: lays out its parts, then builds its text, the actor's stats and its rows. */
void initialize_display_entry(ActorRecord *actor, ItemMenuPart **parts, SpritePartCommand *texture) {
    layout_status_parts_with_hp_bar(actor, parts, texture);
    show_player_name_title_and_status(actor, parts);
    format_and_display_entity_stats(actor, parts);
    populate_display_rows(actor, parts);
}
