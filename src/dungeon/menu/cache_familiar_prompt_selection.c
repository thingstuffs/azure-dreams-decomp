/* Select a carried familiar and a collar, update the status panel and open the assignment menu. */
/* Select a carried familiar and a collar, update the status panel and open the assignment menu. */
#include "script_symbols.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/menu_cache_stats.h"
#include "dungeon/menu_cache.h"
#include "engine/item.h"
#include "dungeon/menu_cache_familiar_prompt.h"
#include "dungeon/menu_cache_paged.h"
#include "engine/menu.h"
#include "engine/object.h"
#include "shared/audio_commands.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "shared/item_ids.h"
#include "slus.h"
#include "shared/pad_state.h"

DungeonItemEntry *find_familiar_assignment_item(ActorRecord *actor) {
    DungeonItemEntry *found = NULL;
    s32 slot = 0;

    do {
        if (resolve_familiar_slot_actor(slot) == actor) {
            s32 index;

            for (index = 0; index < CARRIED_ITEM_COUNT; index++) {
                DungeonItemEntry *item = GAME_STATE->item_list[index];

                if (item != NULL && item->kind == ITEM_KIND_FAMILIAR &&
                    (item->flags & FAMILIAR_RECORD_MASK) == slot) {
                    found = item;
                    break;
                }
            }
            break;
        }
        slot++;
    } while (slot < FAMILIAR_RECORD_COUNT);
    return found;
}

ObjectNodeHeader *begin_familiar_assignment(CachedFamiliarPrompt *prompt) {
    s32 index = prompt->selected_actor_index;
    s32 y = (index % 5) * 24 - 128;
    DungeonItemEntry *item = find_familiar_assignment_item(prompt->actors[index]);

    return create_familiar_assignment_menu(prompt->owner, prompt->selected_actor_index,
                                           0, -180, y, item, prompt->assignment_slot);
}

s32 collect_familiar_actors(DungeonItemEntry **items, ActorRecord **actors) {
    s32 count = 0;

    while (*items != NULL) {
        if ((*items)->kind == ITEM_KIND_FAMILIAR) {
            count++;
            *actors = get_familiar_item_actor(*items);
            actors++;
        }
        items++;
    }
    return count;
}

void move_familiar_prompt_selection(CachedFamiliarPrompt *prompt, s32 index) {
    if (index != prompt->selected_actor_index && prompt->actor_count != 0) {
        s32 page;

        SD_Call(AUDIO_CURSOR_MOVE);
        prompt->selected_actor_index = index;
        prompt->selected_actor = prompt->actors[index];
        page = prompt->selected_actor_index / 5;
        if (page != prompt->current_page) {
            prompt->current_page = page;
            update_familiar_prompt_page(prompt->parts, prompt);
        } else {
            position_familiar_prompt_cursors(prompt->parts, prompt->selected_actor_index);
        }
        change_status_display_target(get_familiar_prompt_actor_status(prompt->owner),
                                     prompt->selected_actor, CACHED_STATUS_PREVIEW_SLOT);
        update_familiar_prompt_description(prompt);
    }
}

void retry_familiar_assignment(CachedFamiliarPrompt *prompt) {
    if (begin_familiar_assignment(prompt) != NULL) {
        NODE_HEADER(prompt)->update_callback = prompt->previous_update;
    }
}

void init_familiar_prompt_request(CachedFamiliarPrompt *prompt, ObjectNodeHeader *owner,
                                  ActorRecord *actor) {
    s32 count;

    prompt->available_slot_mask = get_familiar_menu_state_mask();
    count = collect_familiar_actors(GAME_STATE->item_list, prompt->actors);
    prompt->actor_count = count;
    if (count != 0) {
        prompt->selected_actor_index = find_familiar_prompt_actor(prompt->actors, actor, count);
        prompt->selected_actor = actor;
        prompt->current_page = prompt->selected_actor_index / 5;
        prompt->last_page = (prompt->actor_count - 1) / 5;
    }
    init_familiar_cursor_shape(&prompt->packets->cursor);
    build_familiar_backdrop(&prompt->packets->backdrop);
    set_item_panel_height(prompt->packets, 0);
    prompt->assignment_slot = select_familiar_assignment_slot(prompt->actors[prompt->selected_actor_index],
                                                              COLLAR_SLOT_RED, prompt->available_slot_mask);
    prompt->owner = owner;
    NODE_HEADER(prompt)->update_callback = update_familiar_prompt_opening;
}

void poll_familiar_prompt_input(CachedFamiliarPrompt *prompt) {
    GameWork *work = &g_game_work;
    s32 direction = 0;
    s32 index;

    if (work->controller.held != 0 && prompt->input_enabled != 0) {
        if (work->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            schedule_familiar_prompt_close(prompt->owner);
        } else if (work->controller.pressed & PAD_CROSS) {
            SD_Call(AUDIO_ACCEPT);
            if (prompt->actor_count != 0) {
                if (begin_familiar_assignment(prompt) == NULL) {
                    void (*previous)(CachedFamiliarPrompt *prompt) = NODE_HEADER(prompt)->update_callback;

                    NODE_HEADER(prompt)->update_callback = retry_familiar_assignment;
                    prompt->previous_update = previous;
                }
                disable_familiar_prompt_flow_input(prompt->owner);
            }
        } else if ((work->controller.held & PAD_DIRECTIONS) && prompt->actor_count != 0) {
            s32 slot;

            if (work->controller.pressed & PAD_DIRECTIONS) {
                prompt->repeat_delay = 0;
                if (work->controller.pressed & PAD_LEFT) {
                    direction = -5;
                } else if (work->controller.pressed & PAD_RIGHT) {
                    direction = 5;
                } else if (work->controller.pressed & PAD_UP) {
                    direction = -1;
                } else if (work->controller.pressed & PAD_DOWN) {
                    direction = 1;
                }
            } else if (prompt->repeat_delay >= 9) {
                if (work->controller.held & PAD_LEFT) {
                    direction = -5;
                } else if (work->controller.held & PAD_RIGHT) {
                    direction = 5;
                } else if (work->controller.held & PAD_UP) {
                    direction = -1;
                } else if (work->controller.held & PAD_DOWN) {
                    direction = 1;
                }
                prompt->repeat_delay--;
            } else {
                prompt->repeat_delay++;
                return;
            }
            if (direction != 0) {
                index = advance_index_with_directional_clamp(prompt->selected_actor_index, direction,
                                                             prompt->actor_count);
                slot = select_familiar_assignment_slot(prompt->actors[index], prompt->assignment_slot,
                                                       prompt->available_slot_mask);
                shade_familiar_assignment_slots(prompt->parts, slot);
                prompt->assignment_slot = slot;
                move_familiar_prompt_selection(prompt, index);
            }
        } else if (work->controller.pressed & (PAD_L2 | PAD_R2)) {
            s32 slot;

            SD_Call(AUDIO_CURSOR_MOVE);
            slot = prompt->assignment_slot;
            if (work->controller.pressed & PAD_L2) {
                if (prompt->available_slot_mask & PROMPT_L2_AVAILABLE) {
                    slot = MENU_ACTOR_L2_FAMILIAR;
                }
            } else if (prompt->available_slot_mask & PROMPT_R2_AVAILABLE) {
                slot = MENU_ACTOR_R2_FAMILIAR;
            }
            index = find_familiar_assignment_actor(slot, prompt->selected_actor_index, prompt->actor_count,
                                                   prompt->actors);
            slot = select_familiar_assignment_slot(prompt->actors[index], slot, prompt->available_slot_mask);
            move_familiar_prompt_selection(prompt, index);
            shade_familiar_assignment_slots(prompt->parts, slot);
            prompt->assignment_slot = slot;
        }
    }
    if (test_resident_bitmap_bit(sn_win_sw0)) {
        clear_resident_bitmap_bit(sn_win_sw0);
        schedule_familiar_prompt_close(prompt->owner);
    }
}

/* For an occupied collar, return the first list index that maps to its slot. Keep the current index if the collar is empty or no entry matches. */
/* For an occupied collar, return the first list index that maps to its slot. Keep the current index if the collar is empty or no entry matches. */
s32 find_familiar_assignment_actor(s32 slot, s32 fallback, s32 count, ActorRecord **actors) {
    if (get_cached_player_familiar(slot) != NULL) {
        s32 index;

        for (index = 0; index < count; index++) {
            if (get_menu_actor_index(actors[index]) == slot) {
                return index;
            }
        }
    }
    return fallback;
}
