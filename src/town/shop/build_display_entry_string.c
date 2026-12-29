#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "town/shop.h"
#include "town/shop/position.h"
#include "dungeon/system.h"
#include "town/shop/stat_panel.h"
#include "town/data.h"
#include "engine/text.h"

/* Displays the player's name and title on the first line and the actor's status on the second. */
void show_player_name_title_and_status(struct ActorRecord *actor, ItemMenuPart **parts) {
    char text[64];

    memcpy(text, status_name_line_prefix_text, 5);
    strcat(text, primary_actor_record->creature.name);
    strcat(text, player_name_title_separator);
    strcat(text, town_monster_tamer_title_label_message);
    strcat(text, stat_text_newline);
    /* linked against the dungeon program; no path to it found in the town */
    strcat(text, select_status_text(actor));
    set_display_entry_text_and_position(parts[PLAYER_PANEL_NAME], text, GLYPH_BASE_STYLE, 0x47, 0x88);
}

