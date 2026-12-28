#ifndef FRONTEND_CARD_LOAD_H
#define FRONTEND_CARD_LOAD_H
struct CardDevSaveWork;
/* The devkit's screen for the slot to save to: set-up, release, input and save callbacks. */

#include "common.h"

struct CardDevLoadSlotScreen;
struct S_func_80406AA8_0;
struct ObjectNodeHeader;

#include "shared/object_node.h"

struct ObjectNodeHeader;
struct CardDevSlotWindow;

/* Body of the devkit load screen's slot-window builder object (offsets of the server build). */
typedef struct CardDevLoadSlotScreen {
    struct ObjectNodeHeader *background;
    struct ObjectNodeHeader *information;
    struct ObjectNodeHeader *slot_display;
    struct CardDevSlotWindow *windows[5];
    struct ObjectNodeHeader *request;
    s32 mode;
    s32 window_count;
    s32 selection;
    s32 repeat_ticks;
    void (*state_callback)(struct CardDevLoadSlotScreen *screen);
    s32 dialog_answer;
    s32 countdown;
    s32 operation_state;
} CardDevLoadSlotScreen;

typedef struct CardDevLoadNode {
    ObjectNodeHeader node;
    CardDevLoadSlotScreen body;
} CardDevLoadNode;
struct CardDevLoadNode *card_dev_create_save_destination_screen(struct ObjectNodeHeader *request, s32 mode);

void card_dev_release_save_destination_parts(ObjectNodeHeader *screen);
void card_dev_build_save_destination_windows(struct CardDevLoadSlotScreen *screen);

/* card_devkit_highlight_selected_load_slot.c */
void card_devkit_highlight_save_destination(CardDevLoadSlotScreen *screen);

/* handle_menu_selection_input.c */
void handle_menu_selection_input(CardDevLoadSlotScreen *screen);

/* init_save_header_buffer.c */
void init_save_header_buffer(struct CardDevSaveWork *save, int index, int mode);

/* select_load_slot_callback.c */
void route_save_destination_choice(CardDevLoadSlotScreen *screen);

/* resume_load_menu_input.c */
void card_dev_handle_save_confirm_answer(CardDevLoadSlotScreen *screen);

/* finish_load_slot_check.c */
void card_dev_write_selected_save(CardDevLoadSlotScreen *screen);

#endif
