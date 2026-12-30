#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "engine/menu.h"
#include "slus.h"
#include "shared/pad_state.h"
#include "dungeon/menu_cache.h"

/* Update menu selection from directional and side-switch input, with key repeat and sound. */
void handle_animated_selection_menu_input(AnimatedSelectionMenuBody *menu) {
    GameWork *input;
    s32 next_index;
    s32 repeat_ticks;
    s32 held_buttons;
    s32 index_delta;

    input = &g_game_work;
    index_delta = 0;
    if ((input->controller.held != 0) && (menu->count >= 2)) {
        if (input->controller.held & (PAD_RIGHT | PAD_LEFT)) {
            if (input->controller.pressed & PAD_RIGHT) {
                index_delta = 1;
                menu->repeat_ticks = 0;
                menu->transition_frames = 4;
            } else if (input->controller.pressed & PAD_LEFT) {
                index_delta = -1;
                menu->repeat_ticks = 0;
                menu->transition_frames = 4;
            } else {
                repeat_ticks = menu->repeat_ticks;
                if (repeat_ticks >= 9) {
                    menu->repeat_ticks = repeat_ticks - 2;
                    held_buttons = input->controller.held;
                    if (held_buttons & PAD_RIGHT) {
                        index_delta = 1;
                        menu->transition_frames = 3;
                    } else if (held_buttons & PAD_LEFT) {
                        index_delta = -1;
                        menu->transition_frames = 3;
                    }
                } else {
                    menu->repeat_ticks = repeat_ticks + 1;
                }
            }
        }
        if (index_delta == 0) {
            if (input->controller.pressed & PAD_L2) {
                if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE] != NULL) {
                    next_index = find_resolved_selection_menu_index(menu, MENU_ACTOR_L2_FAMILIAR);
                    menu->transition_frames = 4;
                    index_delta = next_index - menu->selected_index;
                }
            } else if (input->controller.pressed & PAD_R2) {
                if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED] != NULL) {
                    next_index = find_resolved_selection_menu_index(menu, MENU_ACTOR_R2_FAMILIAR);
                    menu->transition_frames = 4;
                    index_delta = next_index - menu->selected_index;
                }
            }
        }
        if (index_delta != 0) {
            SD_Call(AUDIO_PANEL_TURN);
            begin_selection_menu_index_change(menu, index_delta);
        }
    }
}
