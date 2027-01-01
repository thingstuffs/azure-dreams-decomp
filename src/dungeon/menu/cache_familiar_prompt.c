/* Manage the familiar assignment prompt and its status panel, including the two draw orders used as the list opens. */
/* Manage the familiar assignment prompt and its status panel, including the two draw orders used as the list opens. */
#include "engine/sprite.h"
#include "engine/util.h"
#include "engine/texture.h"
#include "dungeon/menu_cache_familiar_prompt.h"
#include "engine/menu/animated_selection_body.h"
#include "dungeon/menu/state.h"
#include "engine/item.h"
#include "engine/node/allocation.h"
#include "shared/game_state.h"
#include "shared/item_ids.h"
#include "slus.h"

static const u8 cached_familiar_prompt_open_draw_order[] __attribute__((aligned(4))) = {
    PROMPT_PANEL, PROMPT_OPENING_PART, PROMPT_ROW_CURSOR, PROMPT_ICONS, 5, 6, 7, 8, PROMPT_NAMES, 10, 11, 12, 13, PROMPT_FAINTED_BASE,
    15, 16, 17, 18, PROMPT_CURSOR_PART, PROMPT_PREVIOUS_PAGE, PROMPT_NEXT_PAGE, PROMPT_R2_BUTTON, PROMPT_L2_BUTTON, PROMPT_R2_MARKER, PROMPT_L2_MARKER, PROMPT_BACKDROP, PROMPT_LEAF, PROMPT_PART_COUNT,
};
static const u8 cached_familiar_prompt_draw_order[] __attribute__((aligned(4))) = {
    PROMPT_PANEL, PROMPT_OPENING_PART, PROMPT_R2_BUTTON, PROMPT_L2_BUTTON, PROMPT_R2_MARKER, PROMPT_L2_MARKER, PROMPT_BACKDROP, PROMPT_LEAF, PROMPT_PART_COUNT,
};

ItemMenuPart *link_open_familiar_prompt_parts(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, cached_familiar_prompt_open_draw_order, PROMPT_PART_COUNT);
}

ItemMenuPart *link_familiar_prompt_parts(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, cached_familiar_prompt_draw_order, PROMPT_PART_COUNT);
}

/* Mark the five familiar name labels for removal, before a page is filled again or the prompt is closed. */
void release_familiar_prompt_labels(ItemMenuPart **parts) {
    s32 index;

    for (index = PROMPT_NAMES; index < PROMPT_FAINTED_BASE; index++) {
        flag_optional_object_for_removal(parts[index]->handler);
    }
}

void release_familiar_prompt(ObjectNodeHeader *node) {
    if (node != NULL) {
        u16 flags;
        s32 pending;
        CachedFamiliarPrompt *prompt = NODE_BODY(node);

        release_familiar_prompt_labels(prompt->parts);
        release_null_terminated_entries(prompt->resources);
        flags = node->flags;
        pending = object_flag_block.flags;
        node->flags = flags | NODE_REMOVE;
        object_flag_block.flags = pending | OBJECT_REMOVE_PENDING;
    }
}

/* No caller or installed slot is known; the node type follows the neighbouring prompt functions and the member at this offset. */
ActorRecord *get_familiar_prompt_selected_actor(ObjectNodeHeader *node) {
    CachedFamiliarPrompt *prompt = NODE_BODY(node);

    return prompt->selected_actor;
}

void enable_familiar_prompt_input(ObjectNodeHeader *node) {
    CachedFamiliarPrompt *prompt = NODE_BODY(node);

    prompt->input_enabled = 1;
}

void disable_familiar_prompt_input(ObjectNodeHeader *node) {
    CachedFamiliarPrompt *prompt = NODE_BODY(node);

    prompt->input_enabled = 0;
}

void release_familiar_prompt_flow_children(CachedFamiliarPromptFlow *flow) {
    release_familiar_prompt(flow->prompt);
    release_menu_entry_object(flow->actor_status);
    enqueue_script_message_command();
}

/* Open the prompt for the familiar in the item list and, when there is one, its status panel.
 * A failed step leaves the block; the release after it frees what was opened. */
ObjectNodeHeader *create_cached_familiar_prompt_flow(ObjectNodeHeader *owner, s32 index) {
    DungeonItemEntry **entries = &GAME_STATE->item_list[index];
    ActorRecord *actor = NULL;
    ObjectNodeHeader *node;
    CachedFamiliarPromptFlow *flow;
    u16 node_flags;
    s32 pending;

    /* BYTES: the block encloses the item search; begun after it, the found-item path is placed after the failure exit (the goto form matches too). */
    do {
        while (*entries != NULL) {
            if ((*entries)->kind == ITEM_KIND_FAMILIAR) {
                actor = get_familiar_item_actor(*entries);
                break;
            }
            entries++;
        }
        node = alloc_list_node(0, &owner->next);
        if (node != NULL) {
            flow = NODE_BODY(node);
            clear_dungeon_menu_flag();
            flow->prompt = open_familiar_prompt(node, actor, -72, -88);
            if (flow->prompt == NULL) {
                break;
            }
            if (actor != NULL) {
                flow->actor_status = create_menu_entry_object(actor, CACHED_STATUS_PREVIEW_SLOT, 72, -112, 512);
                if (flow->actor_status == NULL) {
                    break;
                }
            }
            set_message_mode(MESSAGE_MODE_MENU);
            call_message_mode_handler();
            flow->owner_link.owner = owner;
        }
        return node;
    } while (0);
    release_familiar_prompt_flow_children(flow);
    node_flags = node->flags;
    pending = object_flag_block.flags;
    node->flags = node_flags | NODE_REMOVE;
    object_flag_block.flags = pending | OBJECT_REMOVE_PENDING;
    return NULL;
}

void start_familiar_prompt_close(CachedFamiliarPromptFlow *flow) {
    if (flow != NULL) {
        release_familiar_prompt_flow_children(flow);
        if (ensure_familiar_prompt_close(&flow->owner_link) == NULL) {
            NODE_HEADER(flow)->update_callback = (void (*)())ensure_familiar_prompt_close;
        }
    }
}

void schedule_familiar_prompt_close(ObjectNodeHeader *node) {
    set_menu_display_flag_unless_switched_off();
    node->update_callback = start_familiar_prompt_close;
}

/* Close the prompt and release its selection owner on the next update. */
void schedule_familiar_prompt_cleanup(ObjectNodeHeader *node) {
    set_menu_display_flag_unless_switched_off();
    node->update_callback = finish_familiar_prompt_close;
}

ObjectNodeHeader *release_familiar_prompt_owner(ObjectNodeHeader *header) {
    CachedFamiliarPromptFlow *flow = NODE_BODY(header);

    release_familiar_prompt_flow_children(flow);
    return remove_menu_and_get_owner(header, &flow->owner_link.owner);
}

void finish_familiar_prompt_close(CachedFamiliarPromptFlow *flow) {
    if (flow != NULL) {
        release_familiar_prompt(flow->prompt);
        release_menu_entry_object(flow->actor_status);
        remove_selection_menu_and_owner(flow->owner_link.owner);
        enqueue_script_message_command();
        NODE_MARK_REMOVE(flow);
    }
}

ObjectNodeHeader *get_familiar_prompt_actor_status(ObjectNodeHeader *node) {
    CachedFamiliarPromptFlow *flow = NODE_BODY(node);
    return flow->actor_status;
}

void enable_familiar_prompt_flow_input(ObjectNodeHeader *node) {
    CachedFamiliarPromptFlow *flow = NODE_BODY(node);
    enable_familiar_prompt_input(flow->prompt);
}

void disable_familiar_prompt_flow_input(ObjectNodeHeader *node) {
    CachedFamiliarPromptFlow *flow = NODE_BODY(node);
    disable_familiar_prompt_input(flow->prompt);
}

s32 find_familiar_prompt_actor(ActorRecord **actors, ActorRecord *actor, s32 count) {
    s32 index;
    s32 selected = 0;

    for (index = 0; index < count; index++) {
        if (actors[index] == actor) {
            selected = index;
            break;
        }
    }
    return selected;
}

/* Allocate the draw-part pool and append the command buffer to its resources. */
s32 prepare_familiar_prompt(CachedFamiliarPrompt *prompt, s32 count) {
    s32 ready = 0;
    void **resources = prompt->resources;

    prompt->parts = rebuild_pointer_pool(resources, count, PROMPT_RESOURCE_SLOTS);
    if (prompt->parts != NULL) {
        prompt->packets = append_allocated_node_body(resources, PROMPT_RESOURCE_SLOTS);
        if (prompt->packets != NULL) {
            prompt->part_common.words.rotation_xy = display_vector_defaults.rotation_xy;
            prompt->part_common.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
            prompt->part_common.words.offset_yz = display_vector_defaults.offset_yz;
            set_menu_part_vectors(prompt->parts, &prompt->part_common, PROMPT_PART_COUNT);
            ready = 1;
        }
    }
    return ready;
}

void configure_familiar_prompt_links(CachedFamiliarPrompt *prompt, ItemMenuDisplayLinks *links, MenuDisplayBlock *block,
                                     ItemMenuDisplayPosition *vector, MenuPartCoordinate x, MenuPartCoordinate y) {
    s32 *words = display_block_defaults.words;
    DisplayPositionWords *defaults = &display_vector_defaults;
    s32 rotation_xy;

    block->words[0] = display_block_defaults.words[0];
    block->words[1] = words[1];
    block->words[2] = words[2];
    rotation_xy = display_vector_defaults.rotation_xy;
    block->words[3] = words[3];
    vector->words.rotation_xy = rotation_xy;
    vector->words.rotation_z_offset_x = defaults->rotation_z_offset_x;
    vector->words.offset_yz = defaults->offset_yz;

    links->display = &block->fields;
    links->position = vector;
    links->draw_commands = NULL;
    links->display->x = x.coordinate;
    links->display->y = y.coordinate;
    links->display->depth = 512;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}

void init_familiar_prompt(CachedFamiliarPrompt *prompt, ObjectNodeHeader *owner,
                          ActorRecord *actor, s32 x, s32 y) {
    MenuPartCoordinate horizontal, vertical;
    init_familiar_prompt_request(prompt, owner, actor);
    horizontal.coordinate = x;
    vertical.coordinate = y;
    configure_familiar_prompt_links(prompt, &prompt->links, &prompt->display,
                                    &prompt->position, horizontal, vertical);
    populate_familiar_prompt_parts(prompt, prompt->parts);
}
