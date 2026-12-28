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
AnimatedSelectionEntry *allocate_menu_entry_object(ActorRecord *actor, s32 slot_index, s32 x, s32 y, s32 z)
{
    ShopFirstCallbackObject *state;
    ObjectNodeHeader *object;
    void *sprite;

    object = allocate_flagged_object_node(0);
    state = NODE_BODY(object);
    if (object != 0) {
        if (prepare_menu_entries(state, 25) != 0) {
            sprite = &state->display;
            object->sprite = sprite;
            state->display.next = link_menu_entries(state->parts);
            initialize_menu_entry(state, actor, slot_index, x, y, z);
            object->update_callback = &invoke_menu_callback;
            register_node(object, draw_tinted_node_sprites_scratch);
        } else {
            release_null_terminated_entries(state->allocations);
            object->flags |= NODE_REMOVE;
            object = 0;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    return (AnimatedSelectionEntry *)object;
}

void release_menu_entry_object(AnimatedSelectionEntry *entry)
{
    ShopFirstCallbackObject *state;
    ObjectNodeHeader *object;
    s32 flags;

    if (entry != 0) {
        state = NODE_BODY(entry);
        object = NODE_HEADER(state);
        release_null_terminated_entries(state->allocations);
        release_status_entries(state->parts);
        release_monster_status_request_handles(state);
        flags = object_flag_block.flags;
        object->flags |= NODE_REMOVE;
        object_flag_block.flags = flags | OBJECT_REMOVE_PENDING;
    }
}

ObjectNodeHeader *allocate_menu_pair_default(ObjectNodeHeader *owner, s32 position)
{
    return allocate_menu_pair(owner, position, 0);
}

void update_item_panel_and_poll_input(MenuPanelState *panel)
{
    advance_timed_tagged_stream(&panel->cursor);
    fade_color_to_gray(panel->parts[38], 0);
    fade_color_to_gray(panel->parts[39], 0);
    poll_item_display_input(panel);
}

void advance_menu_panel_scale(MenuPanelState *panel)
{
    panel->links.display->scale_y = (panel->opening_step << 12) / 5;
    panel->opening_step++;
    if (panel->opening_step >= 6) {
        NODE_HEADER(panel)->update_callback = update_item_panel_and_poll_input;
    }
    poll_item_display_input(panel);
}

void invoke_menu_callback(ShopFirstCallbackObject *state)
{
    state->first_callback(state);
}

ItemMenuPart *link_menu_entries(ItemMenuPart **entries)
{
    return build_reverse_indexed_chain(entries, menu_entry_link_table, 25);
}

void initialize_menu_entry(ShopFirstCallbackObject *state, ActorRecord *actor, s32 slot_index, s32 x, s32 y, s32 z)
{
    initialize_positioned_display_templates(&state->display, &state->display_template, &state->display_position, x, y, z);
    reset_status_parts(state);
    initialize_status_state(state, actor, slot_index);
}

s32 prepare_menu_entries(ShopFirstCallbackObject *state, s32 count)
{
    s32 ready = 0;

    state->parts = rebuild_pointer_pool(state->allocations, count, 12);
    if (state->parts != 0) {
        state->resource_position.words.rotation_xy = display_vector_defaults.rotation_xy;
        state->resource_position.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        state->resource_position.words.offset_yz = display_vector_defaults.offset_yz;
        set_menu_part_vectors(state->parts, &state->resource_position, 25);
        ready = 1;
    }
    return ready;
}

/* Each order stops at the first index equal to the entry limit. */
const u8 cached_monster_display_link_table[24] = {
    20, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
    12, 13, 14, 15, 16, 17, 18, 19, 25,
};
const u8 menu_entry_link_table[4] = {24, 21, 22, 25};

ItemMenuPart *link_cached_monster_display_entries(ItemMenuPart **entries)
{
    return build_reverse_indexed_chain(entries, cached_monster_display_link_table, 25);
}
