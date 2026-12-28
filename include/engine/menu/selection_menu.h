#ifndef ENGINE_MENU_SELECTION_MENU_H
#define ENGINE_MENU_SELECTION_MENU_H
#include "common.h"
#include "shared/menu_display.h"

enum {
    SELECTION_COUNT_ROW = 0,
    SELECTION_FIRST_ENTRY = 1,
    SELECTION_CURSOR = 8,
    SELECTION_SECONDARY_CURSOR = 9,
    SELECTION_SECONDARY_ENTRY = 10,
    SELECTION_ROW_COUNT = 17
};

/* Each vector stores rotation x/y/z then translation x/y/z in six
 * halfwords. The drawer and the defaults use three aligned word copies. */
typedef struct MenuSelectionWidgets {
    MenuDisplayNode *rows[SELECTION_ROW_COUNT];
} MenuSelectionWidgets;

struct ObjectNodeHeader;
struct OutlinedGradientCommands;

/* Controller state shared by the input, fade and cleanup callbacks. */
typedef struct MenuSelectionBody {
    void *callback; /* The leading dispatch switches from the gauge ramp to menu input. */
    void (*saved_callback)();
    s32 fade_ticks;
    s32 repeat_ticks;
    s32 animation_frames;
    s32 animation_tick;
    s32 previous_selection;
    s32 selected_entry;
    s32 selected_actor_slot;
    void (*pending_callback)();
    struct ObjectNodeHeader *attachment;
    struct OutlinedGradientCommands *secondary_draw_commands;
    MenuDisplayBlock gauge_block;
    StorageVector gauge_vector;
    u8 pad_4C[0xC];
    MenuDisplayNode gauge; /* The factory installs this embedded display at node +0x0C. */
    MenuSelectionWidgets *widgets;
    void *buffers[12];
    u8 pad_9C[4];
    struct ObjectNodeHeader *owner;
    u8 highlight[6];
    u8 pad_AA[2];
} MenuSelectionBody;

void animate_six_entry_selection_cursor(MenuSelectionWidgets *widgets, MenuSelectionBody *anim);

#endif
