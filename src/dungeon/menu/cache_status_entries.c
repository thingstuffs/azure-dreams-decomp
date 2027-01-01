/* Open the dungeon status panel, switch the actor it shows and release the text for the old display. */
/* Open the dungeon status panel, switch the actor it shows and release the text for the old display. */
#include "town/shop/state.h"
#include "town/shop/monster_status_idle.h"
#include "town/shop/monster_status_initialization_g00634.h"
#include "dungeon/menu_cache.h"
#include "engine/menu/animated_selection_body.h"
#include "dungeon/menu_cache_stats.h"
#include "engine/resource.h"
#include "slus.h"
#include "town/shop.h"

#define CACHED_STATUS_TEMPLATE_COUNT 4
#define CACHED_STATUS_ICON_COUNT 2

const u8 menu_opening_icon_parameters[4] = { 5, 3 };

SpritePartCommand *cached_opening_status_template_by_type[CACHED_STATUS_TEMPLATE_COUNT] = {
    &cached_opening_status_templates[0],
    &cached_opening_status_templates[1],
    &cached_opening_status_templates[2],
    &cached_opening_status_templates[3],
};

/* Append the secondary menu entries and return the first link. */
ItemMenuPart *join_status_display_entries(ItemMenuPart **entries, ShopFirstCallbackObject *status) {
    ItemMenuPart *head;

    head = link_cached_monster_display_entries(entries);
    append_linked_chain(head, link_menu_entries(entries));
    return head;
}

/* Choose the actor display layout using the slot index. */
void build_status_display(ShopFirstCallbackObject *status) {
    if (status->slot_index != CACHED_STATUS_PLAYER_SLOT) {
        init_party_display(status->actor, status->parts, status->texture);
    } else {
        init_actor_status_display(status->actor, status->parts, status->texture);
    }
}

/* Clear the two upper slots and reset the lower panel height. */
void reset_status_parts(ShopFirstCallbackObject *status) {
    s32 slot;

    for (slot = DUNGEON_STATUS_ICON_BASE; slot < DUNGEON_STATUS_ICON_END; slot++) {
        status->parts[slot]->handler = NULL;
    }
    status->parts[DUNGEON_STATUS_PANEL]->handler = &status->panel;
    set_monster_status_panel_height(status->parts[DUNGEON_STATUS_PANEL]->handler, 0);
}

/* Lay out both icons during the five-step opening sequence. */
void layout_cached_opening_icons(ItemMenuPart **parts, s32 opening_step) {
    s32 total_height = 0;
    s32 index;
    s32 spacing;
    s32 entry_id;
    ItemMenuPart *entry;

    for (index = 0; index < CACHED_STATUS_ICON_COUNT; index++) {
        entry = parts[index + DUNGEON_STATUS_ICON_BASE];
        entry_id = select_opening_icon_frame(opening_step, menu_opening_icon_parameters[index]);
        if (index == 0 && opening_step == STATUS_LAST_SPACING_STEP) {
            entry_id--;
        }
        entry->handler = get_opening_icon_handler(entry_id);
        spacing = get_opening_icon_height(entry_id);
        if (spacing == 0x10) {
            entry->position->y = 0;
        } else {
            entry->position->y = total_height - index * 8;
            total_height += spacing;
        }
    }
    spacing = 0;
    if (total_height != 0) {
        spacing = total_height - 0x14;
    }
    set_monster_status_panel_height(parts[DUNGEON_STATUS_PANEL]->handler, spacing);
}

/* Finish opening the status panel and leave its display chain idle. */
void update_status_opening(ShopFirstCallbackObject *status) {
    s16 step = status->opening_step;

    if (step < STATUS_SPACING_STEP_COUNT) {
        layout_cached_opening_icons(status->parts, step);
        status->opening_step++;
        return;
    }
    status->display.next = join_status_display_entries(status->parts, status);
    build_status_display(status);
    status->first_callback = noop_monster_status_idle;
}

/* Release and reset the text handles in the 25-entry display list. */
void release_status_entries(ItemMenuPart **entries) {
    s32 entry_index;
    u8 entry_type;
    ItemMenuPart *entry;
    ItemMenuPartPosition *position;

    for (entry_index = 0; entry_index < CACHED_STATUS_PART_COUNT; entry_index++) {
        entry = entries[entry_index];
        position = entry->position;
        entry_type = position->type;
        if (entry_type == MENU_PART_LABEL_GLYPHS) {
            flag_optional_object_for_removal(entry->handler);
            entries[entry_index]->handler = NULL;
            position = entries[entry_index]->position;
            position->type = MENU_PART_NO_OWNED_TEXT;
        } else if (entry_type == MENU_PART_PARSED_STRING) {
            flag_object_for_removal(entry->handler);
            entries[entry_index]->handler = NULL;
            position = entries[entry_index]->position;
            position->type = MENU_PART_NO_OWNED_TEXT;
        }
    }
}

/* Start the opening animation. Queue a portrait read if the slot lacks a matching species and palette. */
/* Start the opening animation. Queue a portrait read if the slot lacks a matching species and palette. */
void init_status_state(ShopFirstCallbackObject *status, ActorRecord *actor, s32 slot_index) {
    status->slot_index = slot_index;
    status->actor = actor;
    status->unk_0C = 0;
    status->opening_step = STATUS_FIRST_SPACING_STEP;
    status->first_callback = update_status_opening;
    status->texture = get_status_slot_sprite_commands(status->slot_index);
    queue_monster_status_reload(status);
}

void change_status_display_target(ObjectNodeHeader *entry, ActorRecord *actor, s16 slot_index) {
    if (entry != NULL) {
        ShopFirstCallbackObject *status = NODE_BODY(entry);

        release_status_entries(status->parts);
        status->slot_index = slot_index;
        status->actor = actor;
        build_status_display(status);
        queue_monster_status_reload(status);
    }
}
