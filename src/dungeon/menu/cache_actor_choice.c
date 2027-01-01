/* Choose a familiar, set its behaviour and handle the prompt between floors. */
/* Choose a familiar, set its behaviour and handle the prompt to leave the floor. */
#include "frontend/card.h"
#include "dungeon/menu_cache_paged.h"
#include "dungeon/menu_cache.h"
#include "dungeon/player.h"
#include "shared/record_ptrs.h"
#include "engine/text.h"
#include "engine/sprite.h"
#include "engine/graphics.h"
#include "dungeon/menu_cache_actor_choice.h"
#include "engine/effect.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/menu/state.h"
#include "dungeon/menu_cache_familiar_prompt.h"
#include "dungeon/item.h"
#include "dungeon/menu_cache_linked_actor.h"
#include "dungeon/menu_cache_party_menu.h"
#include "dungeon/menu_cache_selection.h"
#include "engine/util.h"
#include "sdk/libgpu_types.h"
#include "engine/node/allocation.h"
#include "engine/runtime.h"
#include "shared/audio_commands.h"
#include "slus/resource_transition_task.h"
#include "shared/game_work.h"
#include "engine/texture.h"
#include "slus.h"
#include "shared/pad_state.h"
#include "shared/action_log_codes.h"

#define BEHAVIOR_BACKDROP_PART 0

/* Gives the selected familiar key 0 and the other key 1. These keys set brightness, vertical position and depth as
 * the selection changes. */
const u8 cached_actor_shade_keys[PARTY_CHOICE_CAPACITY][PARTY_CHOICE_CAPACITY] = { { 0, 1 }, { 1, 0 } };
const SpriteColor cached_actor_shade_colors[2] = { { COLOR_NEUTRAL }, { 0x00282828 } };

void shade_actor_choices(CachedActorChoice *choice) {
    s32 index;

    for (index = 0; index < choice->actor_count; index++) {
        ObjectNodeHeader *entry = choice->entries[index];
        const u8 *row = cached_actor_shade_keys[index];
        s32 start = cached_actor_shade_colors[row[choice->previous_index]].c.r;
        s32 end = cached_actor_shade_colors[row[choice->selected_index]].c.r;
        s32 delta = (end - start) * choice->transition_tick / choice->transition_frames;
        MenuDisplayNode *node = menu_entry_display_head(entry);

        node->block->fields.color.c.r = start + delta;
        node->block->fields.color.c.g = node->block->fields.color.c.r;
        node->block->fields.color.c.b = node->block->fields.color.c.r;
    }
}

/* Move each entry between its two depth and height keys as the transition runs. */
void position_cached_actor_choice_entries(CachedActorChoice *choice) {
    s32 index;

    for (index = 0; index < choice->actor_count; index++) {
        MenuDisplayNode *node = menu_entry_display_head(choice->entries[index]);
        const u8 *row = cached_actor_shade_keys[index];

        SET_KEY_POSITION(node->block->fields.depth, choice, row, 30, 0, 512);
        SET_KEY_POSITION(node->block->fields.y, choice, row, 12, choice->origin_y - 92, 0);
    }
}

/* Fill the selector from the active links on the primary actor. */
void init_actor_choice(CachedActorChoice *choice) {
    fill_cached_choice_actors(choice->actors, &choice->actor_count);
}

/* Returns the index of the menu actor in the choice's actor list, or the actor count if it is not there. The concrete
 * body type is used because each selector has its own field offsets. */
s32 find_actor_choice(CachedActorChoice *choice, s32 actor_index) {
    ActorRecord *actor = get_menu_actor(actor_index);
    s32 actor_count = choice->actor_count;
    s32 index;

    for (index = 0; index < actor_count; index++) {
        if (choice->actors[index] == actor) {
            return index;
        }
    }
    return index;
}

/* Sorts, positions and shades the choices, and switches to idle_actor_choice once the transition's frames are over. */
void update_actor_choice_transition(CachedActorChoice *choice) {
    reorder_actor_choices(choice);
    if (choice->transition_tick++ >= choice->transition_frames) {
        choice->animate = idle_actor_choice;
    }
}

void spread_actor_choices(CachedActorChoice *choice) {
    s32 index;

    if (choice->spacing >= 33) {
        choice->spacing = 32;
        choice->animate = idle_actor_choice;
    }
    for (index = 0; index < choice->actor_count; index++) {
        MenuDisplayNode *node = menu_entry_display_head(choice->entries[index]);
        node->block->fields.x = choice->spacing * index - 92;
    }
    choice->spacing += (40 - choice->spacing) >> 3;
}

/* Reset the transition, wrap the selected index and, outside fusion, refresh the preview. */
void begin_actor_choice_change(CachedActorChoice *choice, s32 delta) {
    choice->transition_tick = 0;
    if (choice->animate == spread_actor_choices) {
        choice->spacing = 32;
        spread_actor_choices(choice);
    }
    choice->animate = update_actor_choice_transition;
    choice->previous_index = choice->selected_index;
    choice->selected_index = advance_index_with_single_wrap(choice->selected_index, delta, choice->actor_count);
    if (choice->fusion_mode == ACTOR_CHOICE_NOTIFY_OWNER) {
        s32 actor_index = get_menu_actor_index(choice->actors[choice->selected_index]);
        set_cached_actor_preview_target(choice->owner, actor_index);
    }
}

/* Process the direction keys, repeat delay and direct actor shortcuts. */
void poll_actor_choice_input(CachedActorChoice *choice) {
    GameWork *input;
    s32 delta;

    input = &g_game_work;
    delta = 0;
    if (input->controller.held != 0 && choice->actor_count >= PARTY_CHOICE_CAPACITY) {
        READ_CACHED_CHOICE_DIRECTION(choice, input, delta);
        if (delta != 0) {
            SD_Call(AUDIO_PANEL_TURN);
            begin_actor_choice_change(choice, delta);
        }
    }
}

/* Apply the installed animation before reading selection input. */
void update_actor_choice(CachedActorChoice *choice) {
    choice->animate(choice);
    poll_actor_choice_input(choice);
}

s32 create_actor_choice_entries(CachedActorChoice *choice) {
    s32 index = 0;
    const u8(*keys)[PARTY_CHOICE_CAPACITY] = cached_actor_shade_keys;

    while (index < PARTY_CHOICE_CAPACITY) {
        ActorRecord *actor = choice->actors[index];

        if (actor != NULL) {
            s32 key = keys[choice->selected_index][index];
            s32 offset_y = key * 12 - 92;

            choice->entries[index] =
                create_menu_entry_object(choice->actors[index], index + 1, choice->spacing * index - 92,
                                         choice->origin_y + offset_y, 512 + key * 30);
            if (choice->entries[index] == NULL) {
                return 0;
            }
        }
        index++;
    }
    choice->transition_tick = 1;
    choice->transition_frames = 1;
    reorder_actor_choices(choice);
    return 1;
}

ObjectNodeHeader *create_actor_choice(ObjectNodeHeader *owner, s32 actor_index, s32 mode,
                                      s32 origin_y, s32 directional_enabled) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);
    if (node != NULL) {
        CachedActorChoice *choice = NODE_BODY(node);

        init_actor_choice(choice);
        choice->selected_index = find_actor_choice(choice, actor_index);
        choice->owner = owner;
        choice->fusion_mode = mode;
        choice->origin_y = origin_y;
        choice->directional_enabled = directional_enabled;
        node->update_callback = update_actor_choice;
        choice->animate = spread_actor_choices;
        if (create_actor_choice_entries(choice) == 0) {
            release_actor_choice(node);
            node = NULL;
        }
    }
    return node;
}

ObjectNodeHeader *create_cached_linked_actor_selector(ObjectNodeHeader *owner, s32 actor_index) {
    return create_actor_choice(owner, actor_index, ACTOR_CHOICE_NOTIFY_OWNER, 0, 1);
}

ObjectNodeHeader *create_fusion_actor_selector(ObjectNodeHeader *owner, s32 actor_index, s32 origin_y) {
    return create_actor_choice(owner, actor_index, ACTOR_CHOICE_FUSION, origin_y, 1);
}

void poll_cached_actor_message_cancel(CachedActorMessage *message) {
    GameWork *input = &g_game_work;

    if (input->controller.held != 0 && (input->controller.pressed & PAD_CIRCLE)) {
        SD_Call(AUDIO_CANCEL);
        NODE_HEADER(message)->update_callback = mark_node_for_removal;
        enqueue_script_message_command();
    }
}

void start_cached_actor_message_transition(CachedActorMessage *message) {
    if (create_resource_transition_task(NODE_HEADER(message)) != NULL) {
        NODE_HEADER(message)->update_callback = read_vram_blocks_when_task_done;
        enqueue_script_message_command();
    }
}

/* The first answer to the prompt between floors schedules a resource transition. Any other answer schedules removal of the message. */
/* The first answer to the floor exit prompt schedules a resource transition. Any other answer schedules removal of the message. */
void poll_cached_actor_message_switch(CachedActorMessage *message) {
    s32 state = poll_window_switch_flags();

    if (state != WINDOW_SWITCH_NONE) {
        void (*next)();

        if (state == WINDOW_SWITCH_FIRST) {
            next = start_cached_actor_message_transition;
        } else {
            next = mark_node_for_removal;
        }
        NODE_HEADER(message)->update_callback = next;
        enqueue_script_message_command();
    } else {
        poll_cached_actor_message_cancel(message);
    }
}

ObjectNodeHeader *create_floor_exit_message(ObjectNodeHeader *owner, s32 unused_argument) {
    ObjectNodeHeader *node = alloc_list_node(0, &owner->next);

    if (node != NULL) {
        CachedActorMessage *message = NODE_BODY(node);

        message->owner = owner;
        set_message_mode(MESSAGE_MODE_EXIT_PROMPT);
        call_message_mode_handler();
        dispatch_two_choice_message_with_suffix(cached_floor_exit_prompt);
        node->update_callback = poll_cached_actor_message_switch;
    }
    return node;
}

static __inline__ s32 brighten_familiar_row(u32 shade) {
    return shade + (shade < 8);
}

void style_familiar_behavior_row(ItemMenuPart *part, ItemMenuPart *label, s32 index, s32 highlight) {
    s32 row_saturation = index * 127;
    s32 base_saturation;
    s32 shade = 8 - highlight;
    s32 dim;
    s32 fade;
    s32 saturation_loss;
    ItemMenuPartPosition *position;
    ItemMenuDisplayPosition *transform = part->vector;

    base_saturation = row_saturation / BEHAVIOR_ROW_COUNT + 128;
    transform->position.rotation_y = -(shade << 8);
    saturation_loss = base_saturation * shade;
    fade = shade * 5;
    dim = -128 - fade * 2;
    position = part->position;
    position->color.c.r = position->color.c.g = position->color.c.b = dim;
    convert_hsv_to_rgb(128, (s16)(base_saturation - saturation_loss / 8), (s16)(HSV_VALUE_MAX - fade * 4),
                       &label->position->color);
}

void update_familiar_behavior_motion(CachedFamiliarBehaviorPanel *panel) {
    s32 selected = panel->selected_index;
    s32 previous = panel->previous_index;
    s32 scaled_tick = panel->transition_tick;
    s32 difference = selected - previous;
    s32 slide;
    s32 base_x;
    s32 row;

    scaled_tick *= 20;
    slide = difference * scaled_tick / panel->transition_frames;
    base_x = 39 - slide;
    panel->parts[12]->position->x = base_x - previous * 20;
    for (row = 0; row < BEHAVIOR_ROW_COUNT; row++) {
        u32 shade = panel->highlight[row];

        panel->highlight[row] = row > panel->selected_index
                                    ? fade_cached_menu_highlight(shade)
                                    : brighten_familiar_row(shade);
        style_familiar_behavior_row(panel->parts[row + 7], panel->parts[row + 2],
                                    row, panel->highlight[row]);
    }
    if (panel->transition_tick < panel->transition_frames) {
        panel->transition_tick++;
    }
}

/* Last selected_index in the reversed familiar behavior list. */
#define BEHAVIOR_LAST_ROW BEHAVIOR_ROW_USE_ALL /* Subtract the mode or row from this index to reverse the display order */

/* Convert the reversed row index back to an AI mode, apply it and pass the command to the action log. */
/* Convert the reversed row index back to an AI mode, apply it and pass the command to the action log. */
void confirm_familiar_behavior(ObjectNodeHeader *node) {
    if (node != NULL) {
        CachedFamiliarBehaviorPanel *panel = NODE_BODY(node);
        s16 actor_index = get_menu_actor_index(panel->actor);
        s32 mode = BEHAVIOR_LAST_ROW - panel->selected_index;
        s16 command_mode = mode;

        set_familiar_ai_mode(actor_index, command_mode);
        append_packed_action_record(&dungeon_player_actor->actor, LOG_ACTION_FAMILIAR_BEHAVIOR, actor_index,
                                    command_mode);
    }
}

void update_familiar_behavior_opening(CachedFamiliarBehaviorPanel *panel) {
    ItemMenuDisplayBlock *display = panel->links.display;

    display->scale_y += (ONE + 3 - display->scale_y) >> 1;
    if (panel->links.display->scale_y >= ONE) {
        panel->links.display->scale_y = ONE;
        NODE_HEADER(panel)->update_callback = poll_familiar_behavior_panel;
    }
    poll_familiar_behavior_panel(panel);
}

void populate_familiar_behavior_labels(CachedFamiliarBehaviorPanel *panel) {
    s32 row = 0;
    SpritePartCommand *graphic = cached_behavior_row_graphic;

    panel->parts[1]->handler = cached_behavior_header_graphic;
    panel->parts[BEHAVIOR_BACKDROP_PART]->handler = panel->packets;
    do {
        s32 number = row + 1;
        char buffer[16];
        char *text;

        panel->parts[row + 7]->handler = graphic;
        text = convert_string_digits_to_small_glyphs(uint_to_dec_str(number, buffer));
        panel->parts[row + 2]->handler = build_positioned_text_glyphs(&panel->packets->labels[row], text,
                                                                      GLYPH_BASE_STYLE);
        row = number;
    } while (row < BEHAVIOR_ROW_COUNT);
    init_scaled_entry_cursor(&panel->cursor, &cached_behavior_cursor_template, &panel->parts[12]->handler);
}

void init_familiar_behavior_display(CachedFamiliarBehaviorPanel *panel,
                                    ItemMenuDisplayLinks *links,
                                    MenuDisplayBlock *display,
                                    ItemMenuDisplayPosition *position) {
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 first_position_word;

    display->words[0] = display_block_defaults.words[0];
    display->words[1] = display_block_defaults.words[1];
    display->words[2] = display_block_defaults.words[2];
    first_position_word = display_vector_defaults.rotation_xy;
    display->words[3] = display_block_defaults.words[3];
    position->words.rotation_xy = first_position_word;
    position->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    position->words.offset_yz = vector_defaults->offset_yz;
    links->display = &display->fields;
    links->position = position;
    links->draw_commands = NULL;
    links->display->x = 72;
    links->display->y = -32;
    links->display->depth = 512;
    links->display->scale_y = 0;
    links->position->position.offset_y = 40;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}

void position_familiar_behavior_cursor(CachedFamiliarBehaviorPanel *panel, s32 selected_index) {
    panel->parts[12]->position->x = 39 - selected_index * 20;
}

void init_familiar_behavior_parts(CachedFamiliarBehaviorPanel *panel) {
    s32 index;
    s32 plate_y;
    s32 label_y;
    u8 shade;

    populate_familiar_behavior_labels(panel);
    index = 0;
    plate_y = 40;
    label_y = 136;
    shade = 95;
    panel->parts[BEHAVIOR_BACKDROP_PART]->position->y = 38;
    do {
        ItemMenuPartPosition *label;

        panel->parts[index + 7]->position->x = 40 - index * 20;
        panel->parts[index + 7]->position->y = plate_y;
        panel->parts[index + 7]->vector->position.offset_x = 40 - index * 20;
        panel->parts[index + 2]->position->x = 164 - index * 20;
        panel->parts[index + 2]->position->y = label_y;
        label = panel->parts[index + 2]->position;
        index++;
        label->color.c.r = label->color.c.g = label->color.c.b = shade;
    } while (index < BEHAVIOR_ROW_COUNT);
    panel->parts[12]->position->y = 54;
    position_familiar_behavior_cursor(panel, panel->selected_index);
}

void init_familiar_behavior_request(CachedFamiliarBehaviorPanel *panel, ObjectNodeHeader *owner, ActorRecord *actor) {
    s32 mode;

    panel->owner = owner;
    panel->actor = actor;
    panel->cursor_idle = 1;
    mode = actor->creature.ai_mode;
    panel->transition_frames = 1;
    panel->selected_index = BEHAVIOR_LAST_ROW - mode;
    init_cached_compact_panel_rectangle(&panel->packets->backdrop);
}

void configure_familiar_behavior_panel(CachedFamiliarBehaviorPanel *panel, ObjectNodeHeader *owner,
                                       ActorRecord *actor) {
    init_familiar_behavior_request(panel, owner, actor);
    init_familiar_behavior_display(panel, &panel->links, &panel->display, &panel->position);
    init_familiar_behavior_parts(panel);
}

s32 prepare_familiar_behavior_parts(CachedFamiliarBehaviorPanel *panel, s32 count) {
    s32 ready = 0;
    void **resources = panel->resources;

    panel->parts = rebuild_pointer_pool(resources, count, BEHAVIOR_RESOURCE_SLOTS);
    if (panel->parts != NULL) {
        ItemMenuDisplayPosition **banks = alloc_entry_slots(resources, BEHAVIOR_ROW_COUNT, BEHAVIOR_RESOURCE_SLOTS);

        if (banks != NULL) {
            bind_familiar_behavior_vectors(panel->parts, banks, &panel->part_vectors);
            panel->packets = append_allocated_node_body(resources, BEHAVIOR_RESOURCE_SLOTS);
            ready = panel->packets != NULL;
        }
    }
    return ready;
}

void remove_familiar_behavior_panel(CachedFamiliarBehaviorPanel *panel) {
    NODE_MARK_REMOVE(panel);
    release_null_terminated_entries(panel->resources);
}

/* The reverse link builder stops at the first index equal to the part count. */
u8 cached_familiar_behavior_draw_order[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 0 };
RECT cached_familiar_behavior_rectangle = { -60, -36, 120, 72 };

void reorder_actor_choices(CachedActorChoice *choice) {
    ObjectNodeHeader *ordered[PARTY_CHOICE_CAPACITY];
    s32 index;

    for (index = 0; index < choice->actor_count; index++) {
        ordered[index] = choice->entries[index];
    }
    sort_with_comparator(ordered, choice->actor_count, sizeof(ordered[0]),
                         compare_selection_menu_entry_order);
    for (index = 0; index < choice->actor_count - 1; index++) {
        link_typed_list_node(ordered[index], ordered[index + 1]);
    }
    position_cached_actor_choice_entries(choice);
    shade_actor_choices(choice);
}

ObjectNodeHeader *create_familiar_behavior_panel(ObjectNodeHeader *owner, ActorRecord *actor) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);

    if (node != NULL) {
        CachedFamiliarBehaviorPanel *panel = NODE_BODY(node);

        if (prepare_familiar_behavior_parts(panel, 13) != 0) {
            set_message_mode(MESSAGE_MODE_FAMILIAR_COMMAND);
            call_message_mode_handler();
            node->sprite = (SpriteFrameState *)&panel->links;
            panel->links.next = link_familiar_behavior_parts(panel->parts);
            configure_familiar_behavior_panel(panel, owner, actor);
            submit_script_with_registered_context(cached_familiar_behavior_descriptions[panel->selected_index]);
            NODE_HEADER(panel)->update_callback = update_familiar_behavior_opening;
            register_node(node, draw_tinted_node_sprites_scratch);
            return node;
        }
        release_null_terminated_entries(panel->resources);
        node->flags |= NODE_REMOVE;
        node = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}

void release_actor_choice(ObjectNodeHeader *node) {
    CachedActorChoice *choice = NODE_BODY(node);

    if (node != NULL) {
        s32 index;
        s32 global_flags;
        u16 node_flags;

        for (index = 0; index < PARTY_CHOICE_CAPACITY; index++) {
            if (choice->entries[index] != NULL) {
                release_menu_entry_object(choice->entries[index]);
            }
        }
        global_flags = object_flag_block.flags;
        node_flags = node->flags;
        node->flags = node_flags | NODE_REMOVE;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
    }
}

void bind_familiar_behavior_vectors(ItemMenuPart **parts, ItemMenuDisplayPosition **banks,
                                    ItemMenuDisplayPosition *common) {
    const u32 vectors_per_bank = MENU_VECTORS_PER_BANK;
    s32 index;

    parts[BEHAVIOR_BACKDROP_PART]->vector = common;
    parts[1]->vector = common;
    parts[12]->vector = common;
    for (index = 0; index < BEHAVIOR_ROW_COUNT; index++) {
        parts[index + 2]->vector = common;
        parts[index + 7]->vector = &banks[index / vectors_per_bank][index % vectors_per_bank];
    }
}

void poll_familiar_behavior_panel(CachedFamiliarBehaviorPanel *panel) {
    GameWork *input = &g_game_work;

    if (input->controller.held != 0) {
        if (input->controller.pressed & PAD_CROSS) {
            ObjectNodeHeader *node;

            SD_Call(AUDIO_ACCEPT);
            node = NODE_HEADER(panel);
            queue_menu_message(node);
            schedule_party_menu_resume(panel->owner);
            confirm_familiar_behavior(node);
        } else if (input->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            queue_menu_message(NODE_HEADER(panel));
            schedule_party_menu_resume(panel->owner);
        } else if (input->controller.held & (PAD_RIGHT | PAD_LEFT)) {
            s32 movement = 0;
            s32 start_delay;

            /* A fresh press starts the same delay in either direction. */
            if (((input->controller.pressed & PAD_LEFT) && (start_delay = (movement = 1))) ||
                ((input->controller.pressed & PAD_RIGHT) && (start_delay = 1, movement = -1))) {
                panel->repeat_delay = start_delay;
                panel->transition_frames = 4;
            } else if (panel->repeat_delay >= 4) {
                panel->repeat_delay -= 2;
                if (input->controller.held & PAD_LEFT) {
                    movement = 1;
                    panel->transition_frames = 3;
                } else if (input->controller.held & PAD_RIGHT) {
                    movement = -1;
                    panel->transition_frames = 3;
                }
            } else {
                panel->repeat_delay++;
            }
            if (movement != 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                panel->cursor_idle = 0;
                panel->transition_tick = 0;
                panel->previous_index = panel->selected_index;
                panel->selected_index = advance_index_with_directional_clamp(panel->selected_index, movement,
                                                                             BEHAVIOR_ROW_COUNT);
                submit_script_with_registered_context(cached_familiar_behavior_descriptions[panel->selected_index]);
            }
        }
    }
    update_familiar_behavior_motion(panel);
    if (panel->cursor_idle == 0 && advance_timed_tagged_stream(&panel->cursor) == 0) {
        panel->cursor_idle = 1;
    }
}

void init_cached_compact_panel_rectangle(PanelRectangleCommands *packet) {
    build_panel_rectangle_packets(packet->slots, &cached_familiar_behavior_rectangle);
    packet->slots[PANEL_RECT_END_MODE_SLOT].mode.flags |= DISPLAY_LAST;
}

ItemMenuPart *link_familiar_behavior_parts(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, cached_familiar_behavior_draw_order, 13);
}
