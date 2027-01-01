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

/* The display nodes of the selection menu, indexed by the SELECTION_ values. Each of the six entries has two, which
 * move and light up together. */
typedef struct MenuSelectionWidgets {
    MenuDisplayNode *rows[SELECTION_ROW_COUNT];
} MenuSelectionWidgets;

struct ObjectNodeHeader;
struct MenuDisplayNode;
struct ObjectPosition;
struct OutlinedGradientCommands;

/* Controller state shared by the input, fade and cleanup callbacks. */
typedef struct MenuSelectionBody {
    /* The step of the menu, run each tick: first the gauge ramp, then the menu input. */
    void (*callback)(struct MenuSelectionBody *menu, struct ObjectPosition *position, struct MenuDisplayNode *gauge);
    void (*saved_callback)(struct MenuSelectionBody *, struct ObjectPosition *, struct MenuDisplayNode *);
    s32 fade_ticks;
    s32 repeat_ticks;
    s32 animation_frames;
    s32 animation_tick;
    s32 previous_selection;
    s32 selected_entry;
    s32 selected_actor_slot;
    void (*pending_callback)(struct MenuSelectionBody *, struct ObjectPosition *, struct MenuDisplayNode *);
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

/* Both halves of a MenuSelectionWidgets row use the same resting brightness. */
/* Start every colour channel at the same level before adding the selection highlight */
#define SELECTION_BASE_SHADE 0x58

#endif
