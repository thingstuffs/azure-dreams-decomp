#include "sdk/libc.h"
#include "engine/sprite.h"
#include "engine/texture.h"
#include "engine/menu.h"
#include "dungeon/menu_cache_linked_actor.h"
#include "dungeon/menu_cache_actor_choice.h"
#include "dungeon/item.h"
#include "engine/item.h"
#include "shared/item_ids.h"
#include "dungeon/menu_cache_familiar_prompt.h"
#include "dungeon/menu_cache_paged.h"
#include "dungeon/menu/state.h"
#include "dungeon/menu_cache_selection.h"
#include "engine/entity/effect_slots.h"
#include "engine/util.h"
#include "sdk/libgpu_types.h"
#include "sdk/strcpy.h"
#include "shared/actor_action_flags.h"
#include "shared/audio_commands.h"
#include "shared/game_work.h"
#include "script_symbols.h"
#include "engine/object.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/def_table.h"
#include "shared/menu_display.h"
#include "engine/effect.h"
#include "engine/node/allocation.h"
#include "shared/monster_ids.h"
#include "slus.h"
#include "engine/graphics.h"
#include "dungeon/effect/screen.h"
#include "shared/pad_state.h"
#include "dungeon/actor.h"
#include "shared/action_log_codes.h"
#include "shared/spell_ids.h"
#include "engine/text.h"

enum { COMMAND_SELECTION_MASK = 0x3F };
enum { COMMAND_FIXED_PREFIX_COUNT = 2 };

void show_cached_linked_actor_notice(void)
{
    show_message_and_wait_button(cached_no_linked_actor_notice);
}

/* Creates the selector and command panel if a familiar is there, else shows the no-familiar notice. Returns the menu
 * node, or 0 on failure. */
ObjectNodeHeader *create_linked_actor_menu(ObjectNodeHeader *owner, s32 actor_index, s32 preserve_owner)
{
    ObjectNodeHeader *node = allocate_list_node(0, &owner->next);

    if (node != 0) {
        CachedLinkedActorMenu *menu = NODE_BODY(node);

        clear_win_sw0_resident_bit();
        menu->owner_link.owner = owner;
        menu->preserve_owner = preserve_owner;
        clear_dungeon_menu_flag();
        if (get_menu_actor_mask() != MENU_ACTOR_MASK_EMPTY) {
            menu->actor_choice = create_cached_linked_actor_selector(node, actor_index);
            menu->command_panel = create_cached_linked_actor_panel(node, actor_index);
            node->update_callback = 0;
            if (menu->actor_choice == 0 || menu->command_panel == 0) {
                release_cached_linked_actor_children(menu);
                node->flags |= NODE_REMOVE;
                node = 0;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        } else {
            node->update_callback = check_cached_linked_actor_close_signal;
            set_message_mode(MESSAGE_MODE_MENU);
            call_message_mode_handler();
            show_cached_linked_actor_notice();
        }
    }
    return node;
}

/* Open the familiar command menu; unlike the submenu, canceling it brings back the owner's selection menu, and
 * finishing it ends the owner. */
ObjectNodeHeader *open_linked_actor_menu(ObjectNodeHeader *owner, s32 position)
{
    return create_linked_actor_menu(owner, position, 0);
}

ObjectNodeHeader *create_linked_actor_submenu(ObjectNodeHeader *owner, s32 position)
{
    return create_linked_actor_menu(owner, position, 1);
}

/* Release both child selectors and clear the actor preview markers. */
void release_cached_linked_actor_children(CachedLinkedActorMenu *menu)
{
    release_actor_choice(menu->actor_choice);
    release_cached_linked_actor_panel(menu->command_panel);
    set_menu_display_flag_unless_switched_off();
    update_selection_tile_markers(0, 0);
    enqueue_script_message_command();
}

void *ensure_cached_linked_actor_close(CachedMenuOwnerLink *link)
{
    void *selection = ensure_selection_menu_and_register_draw(link->owner);

    if (selection != 0) {
        NODE_MARK_REMOVE(link);
    }
    return selection;
}

void start_cached_linked_actor_close(CachedLinkedActorMenu *menu)
{
    release_cached_linked_actor_children(menu);
    if (menu->preserve_owner == 0) {
        if (ensure_cached_linked_actor_close(&menu->owner_link) == 0) {
            NODE_HEADER(menu)->update_callback = (void (*)())ensure_cached_linked_actor_close;
        }
    } else {
        NODE_MARK_REMOVE(menu);
    }
}

void finish_cached_linked_actor_cleanup(CachedLinkedActorMenu *menu)
{
    s32 flags;
    s32 preserve_owner;

    release_cached_linked_actor_children(menu);
    NODE_HEADER(menu)->flags |= NODE_REMOVE;
    flags = object_flag_block.flags;
    preserve_owner = menu->preserve_owner;
    object_flag_block.flags = flags | OBJECT_REMOVE_PENDING;
    if (!preserve_owner) {
        destroy_selection_menu_and_release_owner(menu->owner_link.owner);
    }
}

void set_cached_actor_preview_target(ObjectNodeHeader *node, s32 actor_index)
{
    if (node != 0) {
        CachedLinkedActorMenu *menu = NODE_BODY(node);
        begin_actor_command_update(menu->command_panel, actor_index);
    }
}

void commit_linked_actor_menu_command(ObjectNodeHeader *node)
{
    if (node != 0) {
        CachedLinkedActorMenu *menu = NODE_BODY(node);
        commit_actor_command_panel(menu->command_panel);
    }
}

/* Slide the command cursor toward the selected row and fade or brighten each action row. */
void update_cached_actor_command_row_motion(CachedLinkedActorPanel *panel)
{
    s32 row;
    s32 y;
    s32 previous = panel->previous_row;
    s32 delta = (panel->selected_row - previous) * (panel->transition_tick << 4) / panel->transition_frames;

    y = delta + 10;
    panel->parts[1]->position->y = previous * 16 + y;
    for (row = 0; row < panel->action_count; row++) {
        s32 level = panel->row_highlight[row];
        s32 slide;

        panel->row_highlight[row] = row == panel->selected_row
            ? brighten_cached_menu_highlight(level, panel->transition_frames, panel->transition_tick)
            : fade_cached_menu_highlight(level);
        slide = panel->row_highlight[row];
        panel->parts[row + 26]->position->x = slide + 77;
        panel->parts[row + 38]->position->x = slide + 143;
        panel->parts[row + 2]->position->x = slide + 9;
        panel->parts[row + 14]->position->x = slide + 145;
        panel->parts[row + 26]->position->color.c.r = MENU_ROW_IDLE_RED_GREEN + panel->row_highlight[row] * 3;
        panel->parts[row + 26]->position->color.c.g = MENU_ROW_IDLE_RED_GREEN + panel->row_highlight[row] * 3;
        panel->parts[row + 26]->position->color.c.b = MENU_ROW_IDLE_BLUE + panel->row_highlight[row] * 4;
    }
    if (panel->transition_tick < panel->transition_frames) {
        panel->transition_tick++;
    }
}

/* Find the matching species and command variant before the table terminator. */
const CachedActorActionText *find_cached_actor_action_text(const ActorRecord *actor, s32 variant)
{
    s32 row;
    for (row = 0; cached_linked_actor_action_text[row].species != 0; row++) {
        const CachedActorActionText *entry = &cached_linked_actor_action_text[row];
        if (entry->species == actor->creature.species && entry->variant == variant) {
            return entry;
        }
    }
    return 0;
}

const char *get_species_command_hint(const ActorRecord *actor, s32 variant)
{
    return find_cached_actor_action_text(actor, variant)->hint_text;
}

const char *get_species_command_label(const ActorRecord *actor, s32 variant)
{
    return find_cached_actor_action_text(actor, variant)->row_label;
}

static const u8 linked_actor_grid_draw_order[] __attribute__((aligned(4))) = {
    0, 1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37,
    2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17,
    18, 19, 20, 21, 22, 23, 24, 25, 38, 39, 40, 41, 42, 43,
    44, 45, 46, 47, 48, 49, 50,
};
static const u8 linked_actor_panel_draw_order[] __attribute__((aligned(4))) = {0, 1, 50};

ItemMenuPart *link_cached_actor_grid_parts(ItemMenuPart **parts)
{
    return build_reverse_indexed_chain(parts, linked_actor_grid_draw_order, 50);
}

ItemMenuPart *link_cached_actor_panel_parts(ItemMenuPart **parts)
{
    return build_reverse_indexed_chain(parts, linked_actor_panel_draw_order, 50);
}

const RECT cached_actor_command_panel_rectangle __attribute__((aligned(4))) = {-68, -8, 136, 16};

/* CachedActorActionText.variant selects the species command label and hint. */
enum SpeciesCommandVariant {
    SPECIES_COMMAND_PRIMARY = 0, /* Use the first special action of this species */
    SPECIES_COMMAND_SECONDARY = 1, /* Use the second special action of this species */
};

/* The imported text bank supplies both strings in each species and variant row. */
CachedActorActionText cached_linked_actor_action_text[28] = {
    {MONSTER_SABER, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x76c, cached_linked_actor_strings + 0x72c},
    {MONSTER_SNOWMAN, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x76c,
     cached_linked_actor_strings + 0x6ec},
    {MONSTER_NOISE, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x6cc, cached_linked_actor_strings + 0x6a8},
    {MONSTER_U_BOAT, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x69c, cached_linked_actor_strings + 0x66c},
    {MONSTER_U_BOAT, SPECIES_COMMAND_SECONDARY, cached_linked_actor_strings + 0x64c,
     cached_linked_actor_strings + 0x618},
    {MONSTER_BALOON, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x610, cached_linked_actor_strings + 0x5d8},
    {MONSTER_DREAMIN, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x5c4,
     cached_linked_actor_strings + 0x590},
    {MONSTER_BLUME, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x57c, cached_linked_actor_strings + 0x558},
    {MONSTER_VOLCANO, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x53c,
     cached_linked_actor_strings + 0x518},
    {MONSTER_CYCLONE, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x4fc,
     cached_linked_actor_strings + 0x4fc},
    {MONSTER_MANOEVA, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x4e8,
     cached_linked_actor_strings + 0x4a8},
    {MONSTER_MANOEVA, SPECIES_COMMAND_SECONDARY, cached_linked_actor_strings + 0x484,
     cached_linked_actor_strings + 0x448},
    {MONSTER_BARONG, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x430, cached_linked_actor_strings + 0x3f4},
    {MONSTER_PICKET, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x3d4, cached_linked_actor_strings + 0x3a0},
    {MONSTER_PICKET, SPECIES_COMMAND_SECONDARY, cached_linked_actor_strings + 0x38c,
     cached_linked_actor_strings + 0x358},
    {MONSTER_WEADOG, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x340, cached_linked_actor_strings + 0x30c},
    {MONSTER_STEALTH, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x2f8,
     cached_linked_actor_strings + 0x2b8},
    {MONSTER_VIPER, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x2ac, cached_linked_actor_strings + 0x278},
    {MONSTER_NAPLASS, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x26c,
     cached_linked_actor_strings + 0x234},
    {MONSTER_ZU, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x21c, cached_linked_actor_strings + 0x1e4},
    {MONSTER_MANDARA, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x1d8,
     cached_linked_actor_strings + 0x1b0},
    {MONSTER_KILLER, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x198, cached_linked_actor_strings + 0x170},
    {MONSTER_GARUDA, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x160, cached_linked_actor_strings + 0x120},
    {MONSTER_GLACIER, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x104,
     cached_linked_actor_strings + 0x0c4},
    {MONSTER_TYRANT, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x0b4, cached_linked_actor_strings + 0x090},
    {MONSTER_GOLEM, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x070, cached_linked_actor_strings + 0x038},
    {MONSTER_BALOON, SPECIES_COMMAND_PRIMARY, cached_linked_actor_strings + 0x610, cached_linked_actor_strings + 0x000},
    {0, 0, 0, 0},
};

void reset_actor_command_row_positions(CachedLinkedActorPanel *panel)
{
    s32 row;

    for (row = 0; row < COMMAND_ROW_CAPACITY; row++) {
        panel->parts[row + 26]->position->x = 77;
        panel->parts[row + 26]->position->color.c.r = MENU_ROW_IDLE_RED_GREEN;
        panel->parts[row + 26]->position->color.c.g = MENU_ROW_IDLE_RED_GREEN;
        panel->parts[row + 26]->position->color.c.b = MENU_ROW_IDLE_BLUE;
        panel->parts[row + 2]->position->x = 9;
        panel->parts[row + 14]->position->x = 145;
        panel->parts[row + 38]->position->x = 143;
    }
}

s32 is_actor_command_input_disabled(ActorRecord *actor)
{
    s32 disabled;

    if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
        disabled = get_entity_effect_value(&actor->creature, STATUS_BRAINWASH) != 0;
    } else {
        disabled = 1;
    }
    return disabled;
}

void run_actor_command_input(CachedLinkedActorPanel *panel)
{
    poll_actor_command_panel(panel);
}

void advance_actor_command_grid_opening(CachedLinkedActorPanel *panel)
{
    poll_actor_command_panel(panel);
    panel->links.display->scale_y = panel->animation_step * 1024;
    panel->animation_step++;
    if (panel->animation_step >= 5) {
        panel->animation_step = 0;
        panel->links.next = link_cached_actor_grid_parts(panel->parts);
        NODE_HEADER(panel)->update_callback = finish_actor_command_grid_opening;
    }
}

s32 prepare_actor_command_parts(CachedLinkedActorPanel *panel, s32 count)
{
    s32 ready = 0;
    void **resources = panel->resources;

    panel->parts = rebuild_pointer_pool(resources, count, COMMAND_RESOURCE_SLOTS);
    if (panel->parts != 0) {
        ItemMenuDisplayPosition **vectors = allocate_entry_slots(resources, COMMAND_ROW_CAPACITY,
                                                                 COMMAND_RESOURCE_SLOTS);

        if (vectors != 0) {
            panel->panel_packets = append_allocated_node_body(resources, COMMAND_RESOURCE_SLOTS);
            if (panel->panel_packets != 0) {
                panel->part_vectors.words.rotation_xy = display_vector_defaults.rotation_xy;
                panel->part_vectors.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
                panel->part_vectors.words.offset_yz = display_vector_defaults.offset_yz;
                bind_actor_command_part_vectors(panel->parts, vectors, &panel->part_vectors);
                ready = 1;
            }
        }
    }
    return ready;
}

void initialize_actor_command_linked_blocks(CachedLinkedActorPanel *panel, ItemMenuDisplayLinks *links,
                                                MenuDisplayBlock *display, ItemMenuDisplayPosition *position)
{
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
    links->draw_commands = 0;
    links->display->x = 2;
    links->display->y = -104;
    links->display->depth = 512;
    links->display->scale_y = 0;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}

/* Indices into cached_actor_command_labels used by create_actor_command_label. */
enum CommandLabelIndex {
    COMMAND_TEXT_ABILITY = 0, /* Prefix the normal spell name for an ability */
    COMMAND_TEXT_COMBINED = 1, /* Prefix the spell name for a combined attack */
    COMMAND_TEXT_DISABLED = 2, /* Show the unavailable command label for the reserved zero action */
    COMMAND_TEXT_WAIT = 3, /* Label the command to stay in place */
    COMMAND_TEXT_ATTACK = 4, /* Label a direct attack */
    COMMAND_TEXT_MOVE = 5, /* Label movement in the current direction */
};

void *create_actor_command_label(s32 action, ActorRecord *actor)
{
    char text[64];
    s32 slot;
    slot = action - TURN_ACTION_ABILITY_1;
    if ((u32)slot < ACTOR_ABILITY_COUNT) {
        strcpy(text, cached_actor_command_labels[COMMAND_TEXT_ABILITY]);
        strcat(text, spell_definitions[actor->creature.abilities[slot].id].normal_name);
    } else if ((u32)(slot = action - TURN_ACTION_COMBINED_1) < ACTOR_ABILITY_COUNT) {
        strcpy(text, cached_actor_command_labels[COMMAND_TEXT_COMBINED]);
        strcat(text, spell_definitions[actor->creature.abilities[slot].id].normal_name);
    } else if (action == TURN_ACTION_NONE) {
        strcpy(text, cached_actor_command_labels[COMMAND_TEXT_DISABLED]);
    } else if (action == TURN_ACTION_WAIT) {
        strcpy(text, cached_actor_command_labels[COMMAND_TEXT_WAIT]);
    } else if (action == TURN_ACTION_SPECIAL) {
        strcpy(text, get_species_command_label(actor, SPECIES_COMMAND_PRIMARY));
    } else if (action == TURN_ACTION_SPECIAL_2) {
        strcpy(text, get_species_command_label(actor, SPECIES_COMMAND_SECONDARY));
    } else if (action == TURN_ACTION_ATTACK) {
        strcpy(text, cached_actor_command_labels[COMMAND_TEXT_ATTACK]);
    } else if (action == TURN_ACTION_MOVE) {
        strcpy(text, cached_actor_command_labels[COMMAND_TEXT_MOVE]);
    }

    return create_label_glyph_entries(text, GLYPH_LABEL_STYLE);
}

void populate_actor_command_rows(CachedLinkedActorPanel *panel, ActorRecord *actor)
{
    s32 row;

    panel->parts[0]->handler = get_menu_count_template(panel->action_count);
    {
        ItemMenuPart *cursor = panel->parts[1];
        cursor->handler = is_actor_command_input_disabled(actor) == 0 ? menu_cursor_template : 0;
    }
    row = 0;
    if (row < panel->action_count) {
        u8 *left_template = cached_selection_row_left_template;
        u8 *right_template = cached_selection_row_middle_template;

        do {
            void *label;

            panel->parts[row + 2]->handler = left_template;
            panel->parts[row + 14]->handler = right_template;
            panel->parts[row + 26]->handler = panel->panel_packets;
            label = create_actor_command_label(panel->action_ids[row + 1], actor);
            panel->parts[row + 38]->handler = label;
            row++;
        } while (row < panel->action_count);
    }
}

s32 build_actor_command_options(CachedLinkedActorPanel *panel, u8 *actions, ActorRecord *actor)
{
    s32 count = COMMAND_FIXED_PREFIX_COUNT;

    actions[0] = TURN_ACTION_MOVE;
    actions[1] = TURN_ACTION_ATTACK;
    if (get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0) {
        s32 ability_slot;

        for (ability_slot = 0; ability_slot < ACTOR_ABILITY_COUNT; ability_slot++) {
            if (actor->creature.abilities[ability_slot].id != SPELL_NONE) {
                actions[count++] = ability_slot + TURN_ACTION_ABILITY_1;
                actions[count++] = ability_slot + TURN_ACTION_COMBINED_1;
            }
        }
    }
    if (panel->has_primary_action != 0) {
        actions[count++] = TURN_ACTION_SPECIAL;
    }
    if (panel->has_secondary_action != 0) {
        actions[count++] = TURN_ACTION_SPECIAL_2;
    }
    actions[count] = TURN_ACTION_WAIT;
    return count + 1;
}

s32 count_actor_command_abilities(ActorRecord *actor)
{
    s32 available = 0;
    s32 slot = available;

    do {
        if (actor->creature.abilities[slot].id != SPELL_NONE) {
            available++;
        }
        slot++;
    } while (slot < ACTOR_ABILITY_COUNT);
    return available;
}

static inline s32 familiar_command_flag(s32 species, s32 bit)
{
    const ItemRecord *records = itemCategoryTable[ITEM_KIND_FAMILIAR].records.full;
    u32 flags = records[species].flags;

    return (flags >> bit) & 1;
}

static inline void submit_selected_actor_command_hint(CachedLinkedActorPanel *panel)
{
    const char *hint = get_actor_command_hint(panel->action_ids[panel->selected_row + 1], panel->actor);

    submit_script_with_registered_context(hint);
}

void initialize_actor_command_request(CachedLinkedActorPanel *panel, ObjectNodeHeader *owner, s32 actor_index)
{
    s32 secondary;

    panel->actor_index = actor_index;
    panel->owner = owner;
    panel->actor = get_cached_player_familiar(actor_index);
    panel->ability_count = count_actor_command_abilities(panel->actor);
    panel->has_primary_action = familiar_command_flag(panel->actor->creature.species, 5);
    secondary = familiar_command_flag(panel->actor->creature.species, 6);
    panel->has_secondary_action = secondary;
    /* BYTES: provisional count (the option builder's result replaces it); the flag reloads unsigned, an unsigned field changes the builder's test, and the natural sum order folds the 2 and the 1 into one constant (one word shorter). */
    panel->action_count = secondary + (panel->ability_count * 2 + ((u16)panel->has_primary_action + 2)) + 1;
    panel->action_count = build_actor_command_options(panel, &panel->action_ids[1], panel->actor);
    initialize_linked_actor_panel_packets(panel->panel_packets);
    populate_actor_command_rows(panel, panel->actor);
    panel->selected_row = find_actor_command_row(panel, panel->actor);
    panel->previous_row = panel->selected_row;
    update_selection_tile_markers(panel->actor, panel->action_ids[panel->selected_row + 1]);
    submit_selected_actor_command_hint(panel);
}

void configure_actor_command_panel(CachedLinkedActorPanel *panel, ObjectNodeHeader *owner, s32 actor_index)
{
    initialize_actor_command_request(panel, owner, actor_index);
    initialize_actor_command_linked_blocks(panel, &panel->links, &panel->display, &panel->position);
    initialize_actor_command_row_layout(panel);
}

void clear_actor_command_labels(CachedLinkedActorPanel *panel)
{
    s32 row;

    for (row = 0; row < COMMAND_ROW_CAPACITY; row++) {
        flag_optional_object_for_removal(panel->parts[row + 38]->handler);
        panel->parts[row + 38]->handler = 0;
    }
}

void release_cached_linked_actor_panel(ObjectNodeHeader *node)
{
    if (node != 0) {
        CachedLinkedActorPanel *panel = NODE_BODY(node);

        clear_actor_command_labels(panel);
        release_null_terminated_entries(panel->resources);
        enqueue_script_message_command();
        {
            s32 global_flags = object_flag_block.flags;
            u16 node_flags = node->flags;

            node->flags = node_flags | NODE_REMOVE;
            object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
        }
    }
}

void clear_actor_command_parts(CachedLinkedActorPanel *panel)
{
    s32 index;

    for (index = 0; index < 50; index++) {
        panel->parts[index]->handler = 0;
    }
}

void restart_actor_command_panel(CachedLinkedActorPanel *panel)
{
    clear_actor_command_labels(panel);
    clear_actor_command_parts(panel);
    panel->links.next = link_cached_actor_panel_parts(panel->parts);
    configure_actor_command_panel(panel, panel->owner, panel->actor_index);
    NODE_HEADER(panel)->update_callback = advance_actor_command_grid_opening;
}

void begin_actor_command_update(ObjectNodeHeader *node, s32 actor_index)
{
    if (node != 0) {
        CachedLinkedActorPanel *panel = NODE_BODY(node);

        panel->actor_index = actor_index;
        node->update_callback = animate_actor_command_change;
    }
}

void commit_actor_command_panel(ObjectNodeHeader *node)
{
    if (node != 0) {
        CachedLinkedActorPanel *panel = NODE_BODY(node);

        if (node->update_callback != animate_actor_command_change) {
            apply_actor_command(panel);
        }
    }
}

const char *get_actor_command_hint(s32 action, ActorRecord *actor)
{
    s32 slot = action - TURN_ACTION_ABILITY_1;

    if ((u32)slot < ACTOR_ABILITY_COUNT) {
        const SpellDefinition *definitions = spell_definitions;
        return definitions[actor->creature.abilities[slot].id].normal_description;
    }
    slot = action - TURN_ACTION_COMBINED_1;
    if ((u32)slot < ACTOR_ABILITY_COUNT) {
        const SpellDefinition *definitions = spell_definitions;
        s32 alternate = get_weapon_spell_id(actor->creature.abilities[slot].id);
        return definitions[alternate].alternate_description;
    }
    if (action == TURN_ACTION_ATTACK) {
        return cached_actor_direct_attack_hint;
    }
    if (action == TURN_ACTION_MOVE) {
        return cached_actor_current_direction_move_hint;
    }
    if (action == TURN_ACTION_SPECIAL) {
        return get_species_command_hint(actor, SPECIES_COMMAND_PRIMARY);
    }
    if (action == TURN_ACTION_SPECIAL_2) {
        return get_species_command_hint(actor, SPECIES_COMMAND_SECONDARY);
    }
    {
        const char *label;
        if (action != TURN_ACTION_WAIT) {
            label = cached_actor_command_unavailable_hint;
        } else {
            label = cached_actor_stay_hint;
        }
        return label;
    }
}

void finish_actor_command_grid_opening(CachedLinkedActorPanel *panel)
{
    s32 row;

    poll_actor_command_panel(panel);
    row = 0;
    if (panel->action_count > 0) {
        do {
            ItemMenuDisplayPosition *transform = panel->parts[row + 38]->vector;
            transform->position.rotation_x = ANGLE_QUARTER_TURN - (panel->animation_step + 1) * 256;
            row++;
        } while (row < panel->action_count);
    }

    panel->animation_step++;
    if (panel->animation_step >= 4) {
        panel->animation_step = 0;
        NODE_HEADER(panel)->update_callback = run_actor_command_input;
    }
}

void animate_actor_command_change(CachedLinkedActorPanel *panel)
{
    s32 row = 0;

    if (panel->action_count > 0) {
        do {
            ItemMenuDisplayPosition *transform = panel->parts[row + 38]->vector;
            transform->position.rotation_x = -panel->animation_step * 256;
            row++;
        } while (row < panel->action_count);
    }
    panel->animation_step++;
    if (panel->animation_step >= 5) {
        panel->animation_step = 0;
        restart_actor_command_panel(panel);
        update_selection_tile_markers(panel->actor, panel->action_ids[panel->selected_row + 1]);
    }
}

void initialize_actor_command_row_layout(CachedLinkedActorPanel *panel)
{
    s32 row = 0;

    panel->parts[0]->position->y = panel->action_count * 8 + 2;
    if (panel->action_count > 0) {
        do {
            ItemMenuDisplayPosition *transform;
            s32 offset = row * 16;

            panel->parts[row + 38]->position->x = 142;
            panel->parts[row + 38]->position->y = 130 + offset;
            panel->parts[row + 2]->position->x = 9;
            panel->parts[row + 2]->position->y = 10 + offset;
            panel->parts[row + 14]->position->x = 145;
            panel->parts[row + 14]->position->y = 10 + offset;
            panel->parts[row + 26]->position->x = 77;
            panel->parts[row + 26]->position->y = 10 + offset;
            panel->parts[row + 26]->vector->position.offset_y = 8 + offset;
            transform = panel->parts[row + 26]->vector;
            transform->position.rotation_x = ANGLE_QUARTER_TURN;
            row++;
        } while (row < panel->action_count);
    }
    panel->transition_frames = 1;
    panel->transition_tick = 1;
    reset_actor_command_row_positions(panel);
}

ObjectNodeHeader *create_cached_linked_actor_panel(ObjectNodeHeader *owner, s32 actor_index)
{
    ObjectNodeHeader *node = allocate_flagged_object_node(0);

    if (node != 0) {
        CachedLinkedActorPanel *panel = NODE_BODY(node);

        if (prepare_actor_command_parts(panel, 50) != 0) {
            node->sprite = (SpriteFrameState *)&panel->links;
            panel->links.next = link_cached_actor_panel_parts(panel->parts);
            set_message_mode(MESSAGE_MODE_FAMILIAR_COMMAND);
            call_message_mode_handler();
            save_cached_linked_actor_action_flags(panel);
            configure_actor_command_panel(panel, owner, actor_index);
            NODE_HEADER(panel)->update_callback = advance_actor_command_grid_opening;
            register_node(node, draw_tinted_node_sprites_scratch);
            return node;
        }
        release_null_terminated_entries(panel->resources);
        node->flags |= NODE_REMOVE;
        node = 0;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}

void save_cached_linked_actor_action_flags(CachedLinkedActorPanel *panel)
{
    s32 slot;
    ActorRecord *player = primary_actor_record;

    for (slot = 0; slot < 2; slot++) {
        ActorRecord *actor = player->tail.player.familiars[slot];

        if (actor != 0) {
            panel->saved_action_flags[slot] = actor->creature.action_flags;
        }
    }
}

void restore_cached_linked_actor_action_flags(CachedLinkedActorPanel *panel)
{
    s32 slot;
    ActorRecord *player = primary_actor_record;

    for (slot = 0; slot < 2; slot++) {
        ActorRecord *actor = player->tail.player.familiars[slot];

        if (actor != 0) {
            actor->creature.action_flags = panel->saved_action_flags[slot];
        }
    }
}

void apply_actor_command(CachedLinkedActorPanel *panel)
{
    ActorRecord *actor = get_cached_player_familiar(panel->actor_index);
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    s32 slot;
    s32 action = panel->action_ids[panel->selected_row + 1];

    actor->creature.action_flags = action & COMMAND_SELECTION_MASK;
    slot = panel->actor_index;
    selection->request = MENU_REQUEST_COMMAND;
    /* This request passes the familiar slot in the item word. */
    selected_item_record_alias.subject.familiar_slot = slot;
    if (action != TURN_ACTION_NONE) {
        append_packed_action_record(actor, LOG_ACTION_FAMILIAR_ACTION, (s16)panel->actor_index, actor->creature.action_flags);
        actor->creature.action_flags |= ACTOR_ACTION_PENDING;
    }
}

/* Special selected_row returned by find_actor_command_row when input is disabled. */
enum CommandRowSentinel {
    COMMAND_ROW_DISABLED = -1, /* Select the reserved zero action instead of an available command */
};

s32 find_actor_command_row(CachedLinkedActorPanel *panel, ActorRecord *actor)
{
    s32 row;
    s32 action;

    if (is_actor_command_input_disabled(actor) != 0) {
        return COMMAND_ROW_DISABLED;
    }
    action = (u8)actor->creature.action_flags;
    for (row = 0; row < panel->action_count; row++) {
        if (panel->action_ids[row + 1] == action) {
            break;
        }
    }
    if (row == panel->action_count) {
        row = 0;
    }
    return row;
}

void poll_actor_command_panel(CachedLinkedActorPanel *panel)
{
    GameWork *input = &g_game_work;

    if (input->controller.held != 0) {
        if (is_actor_command_input_disabled(get_cached_player_familiar(panel->actor_index))) {
            if (input->controller.pressed & PAD_CIRCLE) {
                SD_Call(AUDIO_CANCEL);
                restore_cached_linked_actor_action_flags(panel);
                schedule_cached_linked_actor_close(panel->owner);
            }
            return;
        }
        if (input->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            restore_cached_linked_actor_action_flags(panel);
            schedule_cached_linked_actor_close(panel->owner);
        } else if (input->controller.pressed & PAD_CROSS) {
            SD_Call(AUDIO_ACCEPT);
            apply_actor_command(panel);
            schedule_cached_linked_actor_cleanup(panel->owner);
        } else if (input->controller.held & (PAD_UP | PAD_DOWN)) {
            s32 step = 0;

            if (input->controller.pressed & PAD_DOWN) {
                step = 1;
                panel->repeat_delay = 0;
                panel->transition_frames = 3;
            } else if (input->controller.pressed & PAD_UP) {
                step = -1;
                panel->repeat_delay = 0;
                panel->transition_frames = 3;
            } else if (panel->repeat_delay >= 3) {
                panel->repeat_delay--;
                if (input->controller.held & PAD_DOWN) {
                    step = 1;
                    panel->transition_frames = 2;
                } else if (input->controller.held & PAD_UP) {
                    step = -1;
                    panel->transition_frames = 2;
                }
            } else {
                panel->repeat_delay++;
            }
            if (step != 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                panel->transition_tick = 0;
                panel->previous_row = panel->selected_row;
                panel->selected_row = advance_index_with_single_wrap(panel->selected_row, step, panel->action_count);
                submit_selected_actor_command_hint(panel);
                update_selection_tile_markers(panel->actor, panel->action_ids[panel->selected_row + 1]);
            }
        }
    }
    update_cached_actor_command_row_motion(panel);
}

void bind_actor_command_part_vectors(ItemMenuPart **parts, ItemMenuDisplayPosition **banks,
                                            ItemMenuDisplayPosition *common)
{
    const u32 vectors_per_bank = MENU_VECTORS_PER_BANK;
    s32 index;

    parts[0]->vector = common;
    parts[1]->vector = common;
    for (index = 0; index < COMMAND_ROW_CAPACITY; index++) {
        parts[index + 26]->vector = &banks[index / vectors_per_bank][index % vectors_per_bank];
        parts[index + 2]->vector = parts[index + 26]->vector;
        parts[index + 14]->vector = parts[index + 26]->vector;
        parts[index + 38]->vector = parts[index + 26]->vector;
    }
}

void schedule_cached_linked_actor_close(ObjectNodeHeader *node)
{
    if (node != 0) {
        node->update_callback = start_cached_linked_actor_close;
    }
}

void schedule_cached_linked_actor_cleanup(ObjectNodeHeader *node)
{
    if (node != 0) {
        node->update_callback = finish_cached_linked_actor_cleanup;
    }
}

void poll_cached_linked_actor_cancel(CachedLinkedActorMenu *menu)
{
    if (g_game_work.controller.held != 0 && (g_game_work.controller.pressed & PAD_CIRCLE)) {
        SD_Call(AUDIO_CANCEL);
        schedule_cached_linked_actor_close(NODE_HEADER(menu));
    }
}

void check_cached_linked_actor_close_signal(CachedLinkedActorMenu *menu)
{
    if (test_resident_bitmap_bit(sn_win_sw0) != 0) {
        clear_resident_bitmap_bit(sn_win_sw0);
        schedule_cached_linked_actor_close(NODE_HEADER(menu));
    } else {
        poll_cached_linked_actor_cancel(menu);
    }
}

void initialize_linked_actor_panel_packets(struct OutlinedGradientCommands *packets)
{
    init_packet_pair_and_gradient(packets, &cached_actor_command_panel_rectangle);
}
