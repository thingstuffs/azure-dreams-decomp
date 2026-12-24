#ifndef TOWN_SHOP_ITEM_MENU_CURSOR_TRANSITION_G00601_H
#define TOWN_SHOP_ITEM_MENU_CURSOR_TRANSITION_G00601_H
/* Item menu cursor transition declarations. */

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/item_menu.h"
#include "slus/display_commands.h"

/* Slots of the list's part table. The four row columns lie six slots apart. */
enum {
    ITEM_ROW_COUNT_DISPLAY = 0,
    ITEM_ROW_CURSOR = 1,
    ITEM_ROW_LEFT = 2,
    ITEM_ROW_MIDDLE = 8,
    ITEM_ROW_TEXT = 14,
    ITEM_ROW_RIGHT = 20
};

typedef struct ItemMenuTransition {
    void (*callback)(struct ItemMenuTransition *state);
    s32 duration;
    s32 progress;
    s16 start_x;
    s16 start_y;
    struct { s16 low, high; } start_depth;
    struct { s16 low, high; } delta_xy;
    s16 delta_z;
    u8 pad_1A[2];
    s32 end_row;
    s32 start_row;
    s32 animation_step;
    s32 entry_count;
    u8 pad_2C[8];
    s32 unk_34;
    u8 *entry_ids; /* selected callback indices in the display controller */
    struct ObjectNodeHeader *owner;
    OutlinedGradientCommands row_panel; /* +0x40: drawn behind every text row */
    StorageDisplayBlock display;
    ItemMenuDisplayPosition display_position;
    ItemMenuDisplayPosition part_vector;
    ItemMenuDisplayLinks position_links;
    ItemMenuPart *chain; /* head of the part draw chain */
    ItemMenuPart **parts; /* the row part pool; the loaders and release paths pass it as the part list */
    u16 *allocations[6]; /* entry table, two buffers per bank and null terminator */
} ItemMenuTransition;

void style_item_menu_entry_records(ItemMenuTransition *collection);
/* Selection-delay entry address used by the display callback installer. */

struct ObjectNodeHeader;

#endif
