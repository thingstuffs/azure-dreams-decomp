/* Choose a familiar for the party menu and move the entries between the menu and preview columns. */
/* Choose a familiar for the party menu and move the entries between the menu and preview columns. */
#include "dungeon/menu_cache.h"
#include "dungeon/menu_cache_actor_choice.h"
#include "engine/effect.h"
#include "engine/item.h"
#include "dungeon/menu_cache_party_menu.h"
#include "engine/node/allocation.h"
#include "shared/audio_commands.h"
#include "shared/game_work.h"
#include "slus.h"

/* Fade both linked actor entries using the two selection states. */
const u8 cached_party_shade_keys[PARTY_CHOICE_CAPACITY][PARTY_CHOICE_CAPACITY] = { { 0, 1 }, { 1, 0 } };
const SpriteColor cached_party_shade_colors[2] = { { COLOR_NEUTRAL }, { 0x00282828 } };

/* Focus positions at the end of each of the two movement steps. */
const s16 cached_party_focus_positions[2][2] = { { 212, 68 }, { -236, -92 } };
const s16 cached_party_focus_targets[2][2] = { { -236, 68 }, { 212, -92 } };

void shade_party_choices(CachedPartyChoice *choice) {
    s32 index;

    for (index = 0; index < choice->actor_count; index++) {
        ObjectNodeHeader *entry = choice->entries[index];
        const u8 *row = cached_party_shade_keys[index];
        s32 start = cached_party_shade_colors[row[choice->previous_index]].c.r;
        s32 end = cached_party_shade_colors[row[choice->selected_index]].c.r;
        s32 delta = (end - start) * choice->transition_tick / choice->transition_frames;
        MenuDisplayNode *node = menu_entry_display_head(entry);

        node->block->fields.color.c.r = start + delta;
        node->block->fields.color.c.g = node->block->fields.color.c.r;
        node->block->fields.color.c.b = node->block->fields.color.c.r;
    }
}

/* Move each entry between its two depth and height keys as the transition runs. */
void position_cached_party_choice_entries(CachedPartyChoice *choice) {
    s32 index;

    for (index = 0; index < choice->actor_count; index++) {
        MenuDisplayNode *node = menu_entry_display_head(choice->entries[index]);
        const u8 *row = cached_party_shade_keys[index];

        SET_KEY_POSITION(node->block->fields.depth, choice, row, 30, 0, 512);
        SET_KEY_POSITION(node->block->fields.y, choice, row, 12, 0, -96);
    }
}

/* Fill the selector from the active links on the primary actor. */
void init_party_choice(CachedPartyChoice *choice) {
    fill_cached_choice_actors(choice->actors, &choice->actor_count);
}

/* Returns the index of the menu actor in the choice's actor list, or the actor count if it is not there. */
s32 find_party_choice(CachedPartyChoice *choice, s32 actor_index) {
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

/* Position, shade and sort the party choices, and switch to idle_party_choice once the transition's frames are over. */
void update_party_choice_transition(CachedPartyChoice *choice) {
    reorder_party_choices(choice);
    if (choice->transition_tick++ >= choice->transition_frames) {
        choice->animate = idle_party_choice;
    }
}

void spread_party_choices(CachedPartyChoice *choice) {
    s32 index;

    if (choice->spacing >= 33) {
        choice->spacing = 32;
        choice->animate = idle_party_choice;
    }
    for (index = 0; index < choice->actor_count; index++) {
        MenuDisplayNode *node = menu_entry_display_head(choice->entries[index]);
        node->block->fields.x = choice->spacing * index - 92;
    }
    choice->spacing += (40 - choice->spacing) >> 3;
}

/* Reset the transition, wrap the selected index and refresh the preview. */
ObjectNodeHeader *begin_party_choice_change(CachedPartyChoice *choice, s32 delta) {
    choice->transition_tick = 0;
    if (choice->animate == spread_party_choices) {
        choice->spacing = 32;
        spread_party_choices(choice);
    }
    choice->animate = update_party_choice_transition;
    choice->previous_index = choice->selected_index;
    choice->selected_index = advance_index_with_single_wrap(choice->selected_index, delta, choice->actor_count);
    return refresh_party_choice_preview(choice->owner);
}

/* Retry the actor transition while the preview is being prepared. */
void resume_party_choice_transition(CachedPartyChoice *choice) {
    if (begin_party_choice_change(choice, choice->pending_delta) != NULL) {
        if (get_party_preview_mode(choice->owner) == 2) {
            s32 actor_index = get_menu_actor_index(choice->actors[choice->selected_index]);
            update_party_preview_target(choice->owner, actor_index);
        }
        NODE_HEADER(choice)->update_callback = update_party_choice;
    }
}

/* Read directional input and change the selected actor and its preview; if that cannot be done at once, retry on
 * later updates. */
void poll_party_choice_input(CachedPartyChoice *choice) {
    GameWork *input;
    s32 delta;

    input = &g_game_work;
    delta = 0;
    if (input->controller.held != 0) {
        READ_CACHED_CHOICE_DIRECTION(choice, input, delta);
        if (delta != 0) {
            SD_Call(AUDIO_CURSOR_MOVE);
            if (begin_party_choice_change(choice, delta) == NULL) {
                choice->pending_delta = delta;
                NODE_HEADER(choice)->update_callback = resume_party_choice_transition;
            } else if (get_party_preview_mode(choice->owner) == 2) {
                s32 actor_index = get_menu_actor_index(choice->actors[choice->selected_index]);
                update_party_preview_target(choice->owner, actor_index);
            }
        }
    }
}

/* Run both active animations before reading the controller. */
void update_party_choice(CachedPartyChoice *choice) {
    if (choice->animate != NULL) {
        choice->animate(choice);
    }
    if (choice->after_animate != NULL) {
        choice->after_animate(choice);
    }
    poll_party_choice_input(choice);
}

/* Returns the menu actor index of the party member selected in the list. */
s32 get_party_choice_selection(ObjectNodeHeader *node) {
    CachedPartyChoice *choice = NODE_BODY(node);

    return get_menu_actor_index(choice->actors[choice->selected_index]);
}

s32 create_party_choice_entries(CachedPartyChoice *choice) {
    if (choice->actor_count > 0) {
        s32 index = 0;
        const u8(*keys)[PARTY_CHOICE_CAPACITY] = cached_party_shade_keys;

        do {
            s32 slot = index + 1;
            s32 key = keys[choice->selected_index][index];

            choice->entries[index] = create_menu_entry_object(choice->actors[index], slot, choice->spacing * index - 92,
                                                              key * 12 - 96, 512 + key * 30);
            if (choice->entries[index] == NULL) {
                return 0;
            }
            index = slot;
        } while (index < choice->actor_count);
    }
    choice->transition_tick = 1;
    choice->transition_frames = 1;
    reorder_party_choices(choice);
    return 1;
}

ObjectNodeHeader *create_party_actor_choice(ObjectNodeHeader *owner, s32 actor_index) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);

    if (node != NULL) {
        CachedPartyChoice *choice = NODE_BODY(node);

        init_party_choice(choice);
        choice->selected_index = find_party_choice(choice, actor_index);
        choice->directional_enabled = 1;
        choice->owner = owner;
        node->update_callback = update_party_choice;
        choice->animate = spread_party_choices;
        if (create_party_choice_entries(choice) == 0) {
            release_party_actor_choice(node);
            node = NULL;
        }
    }
    return node;
}

void enable_party_choice_directions(ObjectNodeHeader *node) {
    if (node != NULL) {
        CachedPartyChoice *choice = NODE_BODY(node);
        choice->directional_enabled = 1;
    }
}

void disable_party_choice_directions(ObjectNodeHeader *node) {
    if (node != NULL) {
        CachedPartyChoice *choice = NODE_BODY(node);
        choice->directional_enabled = 0;
    }
}

void place_party_choice_focus(CachedPartyChoice *choice) {
    s32 row = 0;

    if (choice->actor_count > 0) {

        do {
            s32 x = cached_party_focus_positions[choice->focus_column][choice->focus_step - 2];
            MenuDisplayBlock *block = menu_entry_display_head(choice->entries[row])->block;

            if (row != 0) {
                x += choice->spacing;
            }
            block->fields.x = x;
            row++;
        } while (row < choice->actor_count);
    }
}

/* Values of CachedPartyChoice.focus_step. */
enum PartyFocusStep {
    PARTY_FOCUS_IDLE = 0, /* Leave focus motion inactive until a new column request starts the collapse */
    PARTY_FOCUS_COLLAPSE = 1, /* Ease the entries toward the outgoing edge while closing the gap between them */
    /* Place the entries at the opposite edge and ease them into the new column while widening the gap */
    PARTY_FOCUS_EXPAND = 2,
    PARTY_FOCUS_FINISH = 3, /* Snap the entries to the final column, reset focus and clear the animation callback */
};

/* Move each entry a quarter of the way toward this step's target, then ease the spacing. */
void ease_cached_party_choice_focus(CachedPartyChoice *choice) {
    s32 row;

    for (row = 0; row < choice->actor_count; row++) {
        s32 column = choice->focus_column;
        s32 step = choice->focus_step;
        s32 target = cached_party_focus_targets[column][step - 1];
        MenuDisplayBlock *block = menu_entry_display_head(choice->entries[row])->block;
        s32 x = block->fields.x;
        s32 distance;
        s32 current;

        distance = target + (column != 0 ? 3 : -3) - x;
        /* BYTES: Read X through the entry again. Using block makes the function 28 bytes shorter. */
        current = menu_entry_display_head(choice->entries[row])->block->fields.x;
        block->fields.x = current + (row != 0 ? distance + choice->spacing : distance) / 4;
    }
    if (choice->focus_step == PARTY_FOCUS_COLLAPSE) {
        choice->spacing -= (choice->spacing + 4) >> 2;
    } else {
        choice->spacing += (32 - choice->spacing) >> 2;
    }
}

void update_party_choice_focus(CachedPartyChoice *choice) {
    if (choice->focus_ticks > 0) {
        ease_cached_party_choice_focus(choice);
        choice->focus_ticks--;
    } else {
        choice->focus_step++;
        if (choice->focus_step < PARTY_FOCUS_FINISH) {
            place_party_choice_focus(choice);
            choice->focus_ticks = 16;
        } else {
            place_party_choice_focus(choice);
            choice->focus_step = PARTY_FOCUS_IDLE;
            choice->after_animate = NULL;
        }
    }
}

ActorRecord *get_party_choice_actor(ObjectNodeHeader *node) {
    CachedPartyChoice *choice = NODE_BODY(node);

    return choice->actors[choice->selected_index];
}

void reorder_party_choices(CachedPartyChoice *choice) {
    ObjectNodeHeader *ordered[PARTY_CHOICE_CAPACITY];
    s32 index;

    for (index = 0; index < choice->actor_count; index++) {
        ordered[index] = choice->entries[index];
    }
    position_cached_party_choice_entries(choice);
    shade_party_choices(choice);
    sort_with_comparator(ordered, choice->actor_count, sizeof(ordered[0]),
                         compare_selection_menu_entry_order_for_party);
    for (index = 0; index < choice->actor_count - 1; index++) {
        link_typed_list_node(ordered[index], ordered[index + 1]);
    }
}

void release_party_actor_choice(ObjectNodeHeader *node) {
    CachedPartyChoice *choice = NODE_BODY(node);

    if (node != NULL) {
        s32 index = 0;
        s32 global_flags = object_flag_block.flags;
        u16 flags = node->flags;

        node->flags = flags | NODE_REMOVE;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
        do {
            if (choice->entries[index] != NULL) {
                release_menu_entry_object(choice->entries[index]);
            }
            index++;
        } while (index < PARTY_CHOICE_CAPACITY);
    }
}

/* If the entries are moving toward the other column, reverse the two steps and the time left in the current step. */
/* If the entries are moving toward the other column, reverse the two steps and the time left in the current step. */
void start_party_choice_focus(ObjectNodeHeader *node, s32 column) {
    CachedPartyChoice *choice = NODE_BODY(node);

    if (node != NULL) {
        void (*callback)(CachedPartyChoice *) = choice->animate;

        if (callback == spread_party_choices) {
            choice->animate = idle_party_choice;
        }
        if (choice->focus_step != PARTY_FOCUS_IDLE) {
            if (choice->focus_column != column) {
                choice->focus_step = 3 - choice->focus_step;
                choice->focus_ticks = 16 - choice->focus_ticks;
            }
        } else {
            choice->focus_step = PARTY_FOCUS_COLLAPSE;
            choice->focus_ticks = 16;
        }
        choice->focus_column = column;
        choice->after_animate = update_party_choice_focus;
    }
}
