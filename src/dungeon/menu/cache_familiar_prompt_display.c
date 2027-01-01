/* Open the familiar list and display five rows per page with the selected familiar's description and collar markers. */
/* Open the familiar list and display five rows per page with the selected familiar's description and collar markers. */
#include "engine/graphics.h"
#include "engine/text.h"
#include "engine/util.h"
#include "engine/menu.h"
#include "dungeon/menu_cache_familiar_prompt.h"
#include "dungeon/menu/state.h"
#include "dungeon/menu_cache_stats.h"
#include "engine/item.h"
#include "shared/item_ids.h"
#include "slus.h"
#include "slus/card_selection_display_data.h"
#include "slus/data.h"
#include "slus/item_menu_primary_page_data.h"

static const CachedFamiliarCursorShape cached_familiar_cursor_shape = {
    DISPLAY_LAST, 0x2a, -56, 9, 64, 64, 128, 0, { 0, 0 }, 112, 16
};

static const u8 cached_familiar_marker_parts[4] = { PROMPT_R2_MARKER, PROMPT_L2_MARKER };

void init_familiar_cursor_shape(CachedFamiliarCursorShape *shape) {
    *shape = cached_familiar_cursor_shape;
}

void set_familiar_previous_page_indicator(ItemMenuPart **parts, s32 show) {
    ItemMenuPart *indicator = parts[PROMPT_PREVIOUS_PAGE];

    if (show) {
        indicator->handler = menu_left_marker_commands;
    } else {
        indicator->handler = NULL;
    }
}

void set_familiar_next_page_indicator(ItemMenuPart **parts, s32 show) {
    ItemMenuPart *indicator = parts[PROMPT_NEXT_PAGE];

    if (show) {
        indicator->handler = menu_right_marker_commands;
    } else {
        indicator->handler = NULL;
    }
}

void position_familiar_prompt_cursors(ItemMenuPart **parts, s32 index) {
    index %= 5;

    parts[PROMPT_CURSOR_PART]->position->x = -56;
    parts[PROMPT_CURSOR_PART]->position->y = index * 16 + 8;
    parts[PROMPT_ROW_CURSOR]->position->x = 0;
    parts[PROMPT_ROW_CURSOR]->position->y = index * 16 - 1;
}

void update_familiar_prompt_page(ItemMenuPart **parts, CachedFamiliarPrompt *prompt) {
    set_familiar_previous_page_indicator(parts, prompt->current_page != 0);
    set_familiar_next_page_indicator(parts, prompt->current_page < prompt->last_page);
    position_familiar_prompt_cursors(parts, prompt->selected_actor_index);
    populate_familiar_page_labels(parts, prompt);
    refresh_familiar_slot_markers(parts, prompt);
}

void update_familiar_prompt_description(CachedFamiliarPrompt *prompt) {
    if (prompt->actor_count != 0) {
        submit_script_with_registered_context(
            monster_species_table[0][prompt->selected_actor->creature.species].description);
    } else {
        show_message_and_wait_button(cached_familiar_empty_description);
    }
}

void run_familiar_prompt_input(CachedFamiliarPrompt *prompt) {
    poll_familiar_prompt_input(prompt);
}

/* CachedFamiliarPrompt.opening_step counts icon updates before the list opens. */
/* After this many opening updates, show the rows and the selected familiar's description */
#define PROMPT_OPENING_STEP_COUNT 5

void update_familiar_prompt_opening(CachedFamiliarPrompt *prompt) {
    if (prompt->opening_step < PROMPT_OPENING_STEP_COUNT) {
        s32 entry = select_opening_icon_frame(prompt->opening_step, 5);
        s32 panel_height;

        prompt->parts[PROMPT_OPENING_PART]->handler = get_opening_icon_handler(entry);
        panel_height = get_opening_icon_height(entry);
        set_item_panel_height(prompt->packets, panel_height == 16 ? 0 : panel_height - 8);
        prompt->opening_step++;
    } else {
        prompt->links.next = link_open_familiar_prompt_parts(prompt->parts);
        update_familiar_prompt_page(prompt->parts, prompt);
        update_familiar_prompt_description(prompt);
        NODE_HEADER(prompt)->update_callback = run_familiar_prompt_input;
    }
    poll_familiar_prompt_input(prompt);
}

static RECT cached_familiar_backdrop_rect = { -23, -8, 46, 16 };

void build_familiar_backdrop(OutlinedGradientCommands *backdrop) {
    fill_primitive_pair(backdrop->outline, &cached_familiar_backdrop_rect);
    build_tinted_gradient_rect(backdrop->fill.slots, &cached_familiar_backdrop_rect,
                               &shared_primitive_color);
}

ObjectNodeHeader *open_familiar_prompt(ObjectNodeHeader *owner, ActorRecord *actor,
                                       s32 x, s32 y) {
    return create_familiar_prompt(owner, actor, x, y);
}

void populate_familiar_page_labels(ItemMenuPart **parts, CachedFamiliarPrompt *prompt) {
    s32 first = prompt->current_page * 5;
    s32 index;

    release_familiar_prompt_labels(parts);
    for (index = first; index < first + 5; index++) {
        s32 row;

        if (index >= prompt->actor_count) {
            break;
        }
        row = index - first;
        parts[row + PROMPT_ICONS]->handler = get_item_icon(ITEM_KIND_FAMILIAR,
                                                           prompt->actors[index]->creature.species);
        parts[row + PROMPT_NAMES]->handler = create_label_glyph_entries(prompt->actors[index]->creature.name,
                                                                        GLYPH_BASE_STYLE);
        parts[row + PROMPT_FAINTED_BASE]->handler =
            prompt->actors[index]->creature.hp == 0 ? prompt->packets->fainted_marker : NULL;
    }
    for (; index < first + 5; index++) {
        s32 row = index - first;

        parts[row + PROMPT_ICONS]->handler = NULL;
        parts[row + PROMPT_NAMES]->handler = NULL;
        parts[row + PROMPT_FAINTED_BASE]->handler = NULL;
    }
}

void refresh_familiar_slot_markers(ItemMenuPart **parts, CachedFamiliarPrompt *prompt) {
    s32 index;
    s32 row;

    parts[PROMPT_R2_MARKER]->handler = NULL;
    parts[PROMPT_L2_MARKER]->handler = NULL;
    if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED] == NULL &&
        (prompt->available_slot_mask & PROMPT_R2_AVAILABLE)) {
        parts[PROMPT_R2_MARKER]->position->x = 49;
        parts[PROMPT_R2_MARKER]->position->y = -1;
        parts[PROMPT_R2_MARKER]->handler = get_familiar_slot_marker(COLLAR_SLOT_RED);
    }
    if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE] == NULL &&
        (prompt->available_slot_mask & PROMPT_L2_AVAILABLE)) {
        parts[PROMPT_L2_MARKER]->position->x = 25;
        parts[PROMPT_L2_MARKER]->position->y = -1;
        parts[PROMPT_L2_MARKER]->handler = get_familiar_slot_marker(COLLAR_SLOT_BLUE);
    }
    row = 0;
    index = prompt->current_page * 5;
    for (; row < 5; row++, index++) {
        s32 slot;

        if (index >= prompt->actor_count) {
            break;
        }
        slot = get_menu_actor_index(prompt->actors[index]);
        if (slot != MENU_ACTOR_NO_FAMILIAR_SLOT) {

            parts[cached_familiar_marker_parts[slot]]->position->x = 48;
            parts[cached_familiar_marker_parts[slot]]->position->y = (row % 5) * 16 + 22;
            parts[cached_familiar_marker_parts[slot]]->handler = get_assigned_familiar_marker(slot);
        }
    }
}

void populate_familiar_prompt_parts(CachedFamiliarPrompt *prompt, ItemMenuPart **parts) {
    ItemMenuPart *part;
    SpritePartTexture *frame;

    build_positioned_text_glyphs(prompt->packets->fainted_marker, cached_familiar_fainted_text, GLYPH_BASE_STYLE);
    parts[PROMPT_OPENING_PART]->handler = NULL;
    parts[PROMPT_PANEL]->handler = prompt->packets;
    if (prompt->actor_count != 0) {
        s32 index;

        parts[PROMPT_CURSOR_PART]->handler = cached_fixed_cursor;
        parts[PROMPT_ROW_CURSOR]->handler = &prompt->packets->cursor;
        position_familiar_prompt_cursors(parts, 0);
        for (index = PROMPT_ICONS; index < PROMPT_NAMES; index++) {
            parts[index]->position->x = -48;
            parts[index]->position->y = (index - PROMPT_ICONS) * 16 + 21;
            parts[index]->handler = NULL;
        }
        for (index = PROMPT_NAMES; index < PROMPT_FAINTED_BASE; index++) {
            parts[index]->position->x = 96;
            parts[index]->position->y = (index - PROMPT_NAMES) * 16 + 136;
            parts[index]->handler = NULL;
        }
        for (index = PROMPT_FAINTED_BASE; index < PROMPT_PREVIOUS_PAGE; index++) {
            parts[index]->position->x = 88;
            parts[index]->position->y = (index - PROMPT_FAINTED_BASE) * 16 + 136;
            parts[index]->handler = NULL;
        }
        parts[PROMPT_PREVIOUS_PAGE]->position->x = -64;
        parts[PROMPT_PREVIOUS_PAGE]->position->y = 48;
        parts[PROMPT_PREVIOUS_PAGE]->handler = NULL;
        parts[PROMPT_NEXT_PAGE]->position->x = 64;
        parts[PROMPT_NEXT_PAGE]->position->y = 48;
        parts[PROMPT_NEXT_PAGE]->handler = NULL;
    }
    parts[PROMPT_R2_BUTTON]->position->x = 40;
    parts[PROMPT_R2_BUTTON]->position->y = -16;
    if (prompt->available_slot_mask & PROMPT_R2_AVAILABLE) {
        parts[PROMPT_R2_BUTTON]->handler = cached_familiar_slot_one_button;
    }
    parts[PROMPT_L2_BUTTON]->position->x = 16;
    parts[PROMPT_L2_BUTTON]->position->y = -16;
    if (prompt->available_slot_mask & PROMPT_L2_AVAILABLE) {
        parts[PROMPT_L2_BUTTON]->handler = cached_familiar_slot_two_button;
    }
    move_familiar_prompt_selection(prompt, prompt->selected_actor_index);
    shade_familiar_assignment_slots(parts, prompt->assignment_slot);

    parts[PROMPT_LEAF]->handler = menu_leaf_template_1;
    part = parts[PROMPT_LEAF];
    frame = part->handler;
    part->position->x = -64 - frame->offset_x;
    part = parts[PROMPT_LEAF];
    frame = part->handler;
    part->position->y = -24 - frame->offset_y;
    parts[PROMPT_BACKDROP]->handler = &prompt->packets->backdrop;
    part = parts[PROMPT_BACKDROP];
    frame = parts[PROMPT_LEAF]->handler;
    part->position->x = -34 - frame->offset_x;
    parts[PROMPT_BACKDROP]->position->y = -16;
}

ObjectNodeHeader *create_familiar_prompt(ObjectNodeHeader *owner, ActorRecord *actor, s32 x, s32 y) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);

    if (node != NULL) {
        CachedFamiliarPrompt *prompt = NODE_BODY(node);

        if (prepare_familiar_prompt(prompt, PROMPT_PART_COUNT) != 0) {
            clear_win_sw0_resident_bit();
            node->sprite = (SpriteFrameState *)&prompt->links;
            prompt->links.next = link_familiar_prompt_parts(prompt->parts);
            init_familiar_prompt(prompt, owner, actor, x, y);
            register_node(node, draw_tinted_node_sprites_scratch);
            enable_familiar_prompt_input(node);
            return node;
        }
        release_null_terminated_entries(prompt->resources);
        node->flags |= NODE_REMOVE;
        node = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}
