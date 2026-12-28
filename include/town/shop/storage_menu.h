#ifndef TOWN_SHOP_STORAGE_MENU_H
#define TOWN_SHOP_STORAGE_MENU_H

#include "common.h"
#include "town/shop/storage_page.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_menu.h"
#include "shared/timed_stream.h"
#include "shared/sprite_part_command.h"
#include "shared/sprite_frame_state.h"

/* Storage menu display parts; offsets follow complete recovered callbacks. */
typedef struct StorageEntryPosition {
    u8 pad_00[8];
    s16 x;
    s16 y;
    u8 pad_0C[2];
    s8 mode;
} StorageEntryPosition;
typedef struct StorageEntry {
    void *text;
    StorageEntryPosition *position;
} StorageEntry;
typedef struct StorageOwner {
    StorageSource *owner;
    u8 pad_04[8];
    s32 edge_flags; /* +0x0C: low two bits mark the control range bounds */
    u8 pad_10[4];
    FrameState cursor; /* +0x14: cursor stream initialize_storage_cursor starts on part 4 */
    u8 pad_20[0x38];
    ItemMenuPart *chain; /* +0x58: part chain installed by create_storage_owner_menu */
    ItemMenuPart **parts; /* +0x5C: the 41-part table initialize_storage_menu_resources builds (StorageMenuObject.parts) */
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
    StorageDisplayBlock display;
    ItemMenuDisplayPosition position;
    ItemMenuDisplayPosition vector;
    ItemMenuDisplayLinks links;
    ItemMenuPart *chain;
    ItemMenuPart **parts;
    void *allocations[8];
} StorageMenuObject;

void arrange_storage_item_columns(StorageEntry **objects);
void refresh_storage_page(StorageOwner *storage);
ItemMenuPart *link_storage_item_menu_parts(ItemMenuPart **parts);
ItemMenuPart *link_storage_owner_menu_parts(ItemMenuPart **parts);
ObjectNodeHeader *create_storage_item_menu(ObjectNodeHeader *owner);
ObjectNodeHeader *create_storage_owner_menu(ObjectNodeHeader *owner);
s32 allocate_monster_status_parts(struct ShopFirstCallbackObject *status, s32 resource);

void update_storage_display_node(ObjectNodeHeader *node);

#endif
