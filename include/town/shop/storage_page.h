#ifndef TOWN_SHOP_STORAGE_PAGE_H
#define TOWN_SHOP_STORAGE_PAGE_H

#include "shared/timed_stream.h"
#include "shared/object_node.h"

struct ItemMenuPart;
struct DungeonItemEntry;

/* A list shown in pages of ten: the icon, text and label builders take the ten entries from current * 10, bounded by count. */
typedef struct StoragePage {
    int current;
    int last;
    int selected_index; /* selected entry index; its last decimal digit is the place on the page */
    int count;
} StoragePage;

/* set_group_last_page_index.c: sets the last page from the count. */
void set_group_last_page_index(StoragePage *group);

/* First and last page bits mark unavailable directions. The shop hides those arrows at grey. Storage hides them
 * immediately. */
#define SHOP_PAGE_IS_LAST 1
#define SHOP_PAGE_IS_FIRST 2

enum {
    ITEM_MOVE_MENU_ITEMS,
    ITEM_MOVE_MENU_STORAGE,
    ITEM_MOVE_MENU_COMMANDS,
    ITEM_MOVE_MENU_COUNT
};

/* Body of the task of the item move menu: the bag on one side, the storage on the other. */
typedef struct ItemMenuInputObject {
    ObjectNodeHeader *menus[ITEM_MOVE_MENU_COUNT]; /* active_list selects one of the first two */
    int active_list;
    int input_repeat_ticks;
    int source_index;
    int destination_index;
    StoragePage groups[2]; /* ITEM_MOVE_MENU_ITEMS and ITEM_MOVE_MENU_STORAGE, as lists */
    struct DungeonItemEntry **lists[2]; /* carried slots followed by the storage pointer list */
    int storage_capacity;
    int option;
} ItemMenuInputObject;

typedef struct AlternateStorageOwner {
    ItemMenuInputObject *source;
    unsigned char pad_04[0x10];
    unsigned int flags;
    unsigned char pad_18[4];
    FrameState cursor;
    unsigned char panel[0x48];
    unsigned char pad_70[0x38];
    struct ItemMenuPart **parts;
} AlternateStorageOwner;
void fill_ten_paged_entry_slots(struct ItemMenuPart **outputs, StoragePage *page_info,
                                struct DungeonItemEntry **entries_base);
void position_alternate_storage_cursors(AlternateStorageOwner *object);

#endif
