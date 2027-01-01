#ifndef TOWN_SHOP_STORAGE_MENU_H
#define TOWN_SHOP_STORAGE_MENU_H

#include "common.h"
#include "town/shop/storage_page.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_menu.h"
#include "shared/timed_stream.h"
#include "shared/sprite_part_command.h"
#include "shared/sprite_frame_state.h"

typedef struct StorageOwner {
    ItemMenuInputObject *owner;
    u8 pad_04[8];
    s32 edge_flags; /* +0x0C: SHOP_PAGE_IS_ bits */
    u8 pad_10[4];
    FrameState cursor; /* +0x14: cursor stream init_storage_cursor starts on part 4 */
    u8 pad_20[0x38];
    ItemMenuPart *chain; /* +0x58: part chain installed by create_storage_owner_menu */
    ItemMenuPart **parts; /* +0x5C: the 41-part table try_alloc_storage_menu_resources builds (StorageMenuObject.parts) */
} StorageOwner;
struct ItemMenuInputObject;
struct ShopFirstCallbackObject;
struct StorageMenuStrips; /* town/shop/display_template_data.h */

typedef struct StorageMenuObject {
    struct ItemMenuInputObject *owner_body;
    ObjectNodeHeader *command_menu_owner;
    s32 open_step;
    u8 pad_0C[4];
    ObjectNodeHeader *storage_list_owner;
    /* The 33-part menu uses these for parts 2..4. The 41-part menu
     * keeps its timed cursor here (StorageOwner.cursor). */
    s32 choice_ticks[3];
    struct StorageMenuStrips *strips;
    MenuDisplayBlock display;
    ItemMenuDisplayPosition position;
    ItemMenuDisplayPosition vector;
    ItemMenuDisplayLinks links;
    ItemMenuPart **parts;
    void *allocations[8];
} StorageMenuObject;

void arrange_storage_item_columns(ItemMenuPart **parts);
void clear_stored_item_page_text_and_fill_names(StorageOwner *storage);
ItemMenuPart *link_storage_command_menu_parts(ItemMenuPart **parts);
ItemMenuPart *link_storage_owner_menu_parts(ItemMenuPart **parts);
ObjectNodeHeader *create_storage_command_menu(ObjectNodeHeader *owner);
ObjectNodeHeader *create_storage_owner_menu(ObjectNodeHeader *owner);

void refresh_stored_item_page_node(ObjectNodeHeader *node);

/* StorageMenuObject indexes button parts directly and choice_ticks relative to the first button. */
enum StorageChoice {
    STORAGE_CHOICE_NONE = -1, /* Leave the timers and colors alone when no choice button was pressed */
    STORAGE_CHOICE_CROSS = 2, /* Flash the Cross button and use its part as the start of the timer range */
    STORAGE_CHOICE_TRIANGLE = 3, /* Flash the Triangle button */
    STORAGE_CHOICE_CIRCLE = 4, /* Flash the Circle button */
    STORAGE_CHOICE_END = 5, /* Stop before the first part after the choice buttons */
};

#endif
