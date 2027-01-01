/* Create and release actor status displays and run the inventory panel's opening and input callbacks. */
/* Create and release actor status displays and run the inventory panel's opening and input callbacks. */
#include "shared/menu_display.h"
#include "engine/item.h"
#include "town/shop/state.h"
#include "town/shop/monster_status_initialization_g00634.h"
#include "dungeon/menu_cache_stats.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "dungeon/menu_cache.h"
#include "engine/util.h"
#include "engine/effect.h"
#include "engine/menu/animated_selection_body.h"

/* The decoded bank uses 25 entries; the existing town constructor uses 24. */
ObjectNodeHeader *create_menu_entry_object(ActorRecord *actor, s32 slot_index, s32 x, s32 y, s32 z) {
    ShopFirstCallbackObject *status;
    ObjectNodeHeader *object;
    void *display;

    object = alloc_flagged_object_node(0);
    status = NODE_BODY(object);
    if (object != NULL) {
        if (prepare_menu_entries(status, CACHED_STATUS_PART_COUNT) != 0) {
            display = &status->display;
            object->sprite = display;
            status->display.next = link_menu_entries(status->parts);
            init_menu_entry(status, actor, slot_index, x, y, z);
            object->update_callback = &invoke_menu_callback;
            register_node(object, draw_tinted_node_sprites_scratch);
        } else {
            release_null_terminated_entries(status->allocations);
            object->flags |= NODE_REMOVE;
            object = NULL;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    return object;
}

void release_menu_entry_object(ObjectNodeHeader *entry) {
    ShopFirstCallbackObject *status;
    ObjectNodeHeader *object;
    s32 flags;

    if (entry != NULL) {
        status = NODE_BODY(entry);
        object = NODE_HEADER(status);
        release_null_terminated_entries(status->allocations);
        release_status_entries(status->parts);
        release_monster_status_request_handles(status);
        flags = object_flag_block.flags;
        object->flags |= NODE_REMOVE;
        object_flag_block.flags = flags | OBJECT_REMOVE_PENDING;
    }
}

ObjectNodeHeader *create_menu_pair_default(ObjectNodeHeader *owner, s32 position) {
    return create_menu_pair(owner, position, 0);
}

void update_item_panel_and_poll_input(MenuPanelState *panel) {
    advance_timed_tagged_stream(&panel->cursor);
    fade_color_to_gray(panel->parts[ITEM_PART_PREVIOUS_PAGE], 0);
    fade_color_to_gray(panel->parts[ITEM_PART_NEXT_PAGE], 0);
    poll_item_display_input(panel);
}

/* Poll for input as the panel opens vertically. Start updating the cursor and page indicators after it reaches full height. */
/* Poll for input as the panel opens vertically. Start updating the cursor and page indicators after it reaches full height. */
void update_menu_panel_scale(MenuPanelState *panel) {
    panel->links.display->scale_y = (panel->opening_step << 12) / 5;
    panel->opening_step++;
    if (panel->opening_step >= 6) {
        NODE_HEADER(panel)->update_callback = update_item_panel_and_poll_input;
    }
    poll_item_display_input(panel);
}

void invoke_menu_callback(ShopFirstCallbackObject *state) {
    state->first_callback(state);
}

ItemMenuPart *link_menu_entries(ItemMenuPart **entries) {
    return build_reverse_indexed_chain(entries, menu_entry_link_table, CACHED_STATUS_PART_COUNT);
}

void init_menu_entry(ShopFirstCallbackObject *status, ActorRecord *actor, s32 slot_index, s32 x, s32 y, s32 z) {
    MenuPartCoordinate part_y;
    MenuPartCoordinate part_z;

    part_y.coordinate = y;
    part_z.coordinate = z;
    init_positioned_display_templates(&status->display, &status->display_template, &status->display_position, x, part_y,
                                      part_z);
    reset_status_parts(status);
    init_status_state(status, actor, slot_index);
}

s32 prepare_menu_entries(ShopFirstCallbackObject *status, s32 count) {
    s32 ready = 0;

    status->parts = rebuild_pointer_pool(status->allocations, count, 12);
    if (status->parts != NULL) {
        status->resource_position.words.rotation_xy = display_vector_defaults.rotation_xy;
        status->resource_position.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        status->resource_position.words.offset_yz = display_vector_defaults.offset_yz;
        set_menu_part_vectors(status->parts, &status->resource_position, CACHED_STATUS_PART_COUNT);
        ready = 1;
    }
    return ready;
}

/* Each order stops at the first index equal to the entry limit. */
const u8 cached_monster_display_link_table[24] = {
    MONSTER_PANEL_ASSIGNMENT_MARKER, STATUS_PART_SHARED_SPRITE, STATUS_PART_PICTURE, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
    12, 13, 14, 15, 16, 17, STATUS_PART_STAT_VALUES, STATUS_PART_STAT_LABELS, CACHED_STATUS_PART_COUNT,
};
const u8 menu_entry_link_table[4] = { DUNGEON_STATUS_PANEL, DUNGEON_STATUS_ICON_BASE, DUNGEON_STATUS_SECOND_ICON,
                                      CACHED_STATUS_PART_COUNT };

ItemMenuPart *link_cached_monster_display_entries(ItemMenuPart **entries) {
    return build_reverse_indexed_chain(entries, cached_monster_display_link_table, CACHED_STATUS_PART_COUNT);
}
