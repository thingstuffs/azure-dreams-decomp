#ifndef FRONTEND_CARD_LOAD_H
#define FRONTEND_CARD_LOAD_H
struct CardDevSaveWork;
/* The devkit's screen for the slot to save to: set-up, release, input and save callbacks. */

#include "common.h"

struct CardDevSaveDestinationScreen;
struct S_func_80406AA8_0;
struct ObjectNodeHeader;

#include "shared/object_node.h"
#include "frontend/card/save_slot.h"

struct ObjectNodeHeader;
struct CardDevSlotWindow;

/* The devkit's save destination screen builds five slot windows and keeps the selection and callback here. Offsets
 * follow the server build. */
typedef struct CardDevSaveDestinationScreen {
    struct ObjectNodeHeader *background;
    struct ObjectNodeHeader *information;
    struct ObjectNodeHeader *slot_display;
    struct CardDevSlotWindow *windows[CARD_SLOT_COUNT];
    struct ObjectNodeHeader *request;
    s32 mode;
    s32 window_count;
    s32 selection;
    s32 repeat_ticks;
    void (*state_callback)(struct CardDevSaveDestinationScreen *screen);
    s32 dialog_answer;
    s32 countdown;
    s32 operation_state;
} CardDevSaveDestinationScreen;

typedef struct CardDevSaveDestinationNode {
    ObjectNodeHeader node;
    CardDevSaveDestinationScreen body;
} CardDevSaveDestinationNode;
struct CardDevSaveDestinationNode *card_dev_create_save_destination_screen(struct ObjectNodeHeader *request, s32 mode);

void card_dev_release_save_destination_parts(ObjectNodeHeader *screen);
void card_dev_build_save_destination_windows(struct CardDevSaveDestinationScreen *screen);

/* card_devkit_highlight_save_destination.c */
void card_devkit_highlight_save_destination(CardDevSaveDestinationScreen *screen);

/* handle_menu_selection_input.c */
void handle_menu_selection_input(CardDevSaveDestinationScreen *screen);

/* init_save_header_buffer.c */
void init_save_header_buffer(struct CardDevSaveWork *save, int index, int mode);

/* route_save_destination_choice.c */
void route_save_destination_choice(CardDevSaveDestinationScreen *screen);

/* card_dev_handle_save_confirm_answer.c */
void card_dev_handle_save_confirm_answer(CardDevSaveDestinationScreen *screen);

/* card_dev_write_selected_save.c */
void card_dev_write_selected_save(CardDevSaveDestinationScreen *screen);

#endif
