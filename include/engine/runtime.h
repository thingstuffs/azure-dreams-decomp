#ifndef ENGINE_RUNTIME_H
#define ENGINE_RUNTIME_H
#include "engine/menu/animated_selection_body.h"
/* Runtime flags, dungeon exit processing and shared CD, menu and message routines. */

#include "common.h"

struct ObjectNodeHeader;

/* refresh_items_and_bank_dungeon_money.c */
void refresh_items_and_bank_dungeon_money(void);

/* cd_command_queue.c */
void cd_inc_retry_counters(void);

/* clear_resident_bit.c */
void clear_resident_bit(s16 bit_id);

/* actor_selection_menu.c */
s32 create_animated_selection_menu_entries(AnimatedSelectionMenuBody *menu);

/* destroy_animated_selection_menu.c */
void destroy_animated_selection_menu(struct ObjectNodeHeader *entity);

/* message_commands.c */
int poll_window_switch_flags(void);

/* set_resident_bit.c */
void set_resident_bit(s16 bit_id);

/* set_dungeon_exit_flags.c */
void set_dungeon_exit_flags(s32 successful);

/* test_resident_bit.c */
s32 func_80033BC0(s16 value);
s32 test_resident_bit(s16 bit_id);

/* poll_window_switch_flags returns the first pending message switch and clears it. */
enum WindowSwitchResult {
    WINDOW_SWITCH_NONE = 0, /* No choice is pending. Keep polling for a choice or cancellation */
    WINDOW_SWITCH_FIRST = 1, /* Clear the first switch and report the first choice */
    WINDOW_SWITCH_SECOND = 2, /* Clear the second switch and report the second choice */
    WINDOW_SWITCH_THIRD = 3, /* Clear the third switch and report the third choice */
};

#endif
