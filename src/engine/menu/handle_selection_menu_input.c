#include "shared/audio_commands.h"
#include "common.h"
#include "shared/object_node.h"
#include "engine/menu/selection_menu.h"
#include "shared/game_work.h"
#include "engine/menu.h"
#include "slus.h"
#include "engine/effect.h"
#include "shared/pad_state.h"


/* Handles object state changes and directional index updates from global input flags. */
void handle_selection_menu_input(MenuSelectionBody *obj)
{
    s32 action_flags;
    s32 direction;

    if (g_game_work.buttons != 0) {
        action_flags = (g_game_work.pressed_buttons);
        if (action_flags & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            begin_selection_menu_teardown_and_fade(NODE_HEADER(obj));
        } else if (action_flags & PAD_CROSS) {
            SD_Call(AUDIO_ACCEPT);
            obj->result = resolve_selected_menu_entry(obj->attachment);
            if (call_menu_state_callback(obj) == 0) {
                void (*prev_callback)() = NODE_HEADER(obj)->update_callback;

                NODE_HEADER(obj)->update_callback = (void (*)())run_state_callback_and_restore;
                obj->saved_callback = prev_callback;
            } else {
                release_selection_menu_object(NODE_HEADER(obj));
            }
        } else if (g_game_work.buttons & (PAD_UP | PAD_DOWN)) {
            direction = 0;
            if (action_flags & PAD_DOWN) {
                direction = 1;
                obj->repeat_ticks = 0;
                obj->animation_frames = 3;
            } else if (action_flags & PAD_UP) {
                direction = -1;
                obj->repeat_ticks = 0;
                obj->animation_frames = 3;
            } else if (obj->repeat_ticks >= 3) {
                s32 repeat_flags;

                obj->repeat_ticks = obj->repeat_ticks - 1;
                repeat_flags = g_game_work.buttons;
                if (repeat_flags & PAD_DOWN) {
                    direction = 1;
                    obj->animation_frames = 2;
                } else if (repeat_flags & PAD_UP) {
                    direction = -1;
                    obj->animation_frames = 2;
                }
            } else {
                obj->repeat_ticks = obj->repeat_ticks + 1;
            }
            if (direction != 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                obj->previous_selection = obj->selected_entry;
                obj->animation_tick = 0;
                obj->selected_entry = advance_index_with_single_wrap(obj->selected_entry, direction, 6);
            }
        }
    }
    animate_six_entry_selection_cursor(obj->widgets, obj);
}
