#ifndef DUNGEON_MENU_STATE_H
#define DUNGEON_MENU_STATE_H

/* Function contracts owned by src/dungeon/menu/state/ (decision 74; maintained by tools/headers). */
#include "common.h"
struct DungeonItemEntry;

/* Setup supplies the player node and the second argument. The selected menu
 * or exit callback returns the node whose removal the player waits for. */
typedef struct DungeonMenuAction {
    void *(*open)(void *, void *);
    struct ObjectNodeHeader *owner;
    void *argument;
} DungeonMenuAction;

extern void *dungeon_menu_action_state[];

/* Item selection at the tail of the reference tile object. Request 12 uses
 * the item word to pass a familiar slot index to the player dispatcher. */
typedef struct DungeonMenuItemSelection {
    struct DungeonItemEntry *item;
    struct DungeonItemEntry *secondary_item;
    s32 request;
} DungeonMenuItemSelection;

extern DungeonMenuItemSelection selected_item_record_alias;

struct AnimatedMenuPanelNode;
struct ObjectNodeHeader;

typedef enum ItemViewChild {
    ITEM_VIEW_WINDOW,
    ITEM_VIEW_MENU,
    ITEM_VIEW_SELECTION,
    ITEM_VIEW_CHILD_COUNT
} ItemViewChild;

/* Leading index and category read from either an item entry or an editor request. */
typedef struct ItemViewDescriptor {
    u8 index;
    u8 category;
} ItemViewDescriptor;

/* The item view keeps the three child nodes and their auxiliary panels. */
typedef struct ItemViewBody {
    s32 view_context;
    char *item_text;
    char *fallback_text;
    s32 child_index;
    s32 callback_context;
    s32 item_category;
    s32 view_mode;
    s32 item_index;
    struct ObjectNodeHeader *children[ITEM_VIEW_CHILD_COUNT];
    struct AnimatedMenuPanelNode *panels[3];
} ItemViewBody;

void set_item_data_from_lookup(ItemViewBody *result, ItemViewDescriptor *item, char *data);
void release_entity_children(ItemViewBody *view);
void release_entity_and_flag_removal(ItemViewBody *view);

void clear_dungeon_menu_flag(void);
void set_dungeon_menu_flag_if_idle(void);


#endif
