#ifndef DUNGEON_MENU_STATE_H
#define DUNGEON_MENU_STATE_H

/* Declarations of the menu action, the player's choice in a menu the item view and the menu flag routines. */
#include "common.h"
struct DungeonItemEntry;

/* Setup supplies the player node; the input paths store the second argument. The selected menu
 * or exit callback returns the node whose removal the player waits for. */
typedef struct DungeonMenuAction {
    struct ObjectNodeHeader *(*open)(struct ObjectNodeHeader *owner, s32 argument);
    struct ObjectNodeHeader *owner;
    s32 argument; /* second argument of open: MENU_ACTOR_PLAYER, or the slot index of a familiar command */
} DungeonMenuAction;

/* DungeonMenuItemSelection.request: what the player chose in a menu, for process_dungeon_menu_selection; 0 when there is nothing to do. Most names are the
 * words of the menu. */
enum DungeonMenuRequest {
    MENU_REQUEST_NONE = 0, /* Clear the pending menu action */
    MENU_REQUEST_EQUIP = 1,
    MENU_REQUEST_TAKE_OFF = 2,
    MENU_REQUEST_USE = 3,
    MENU_REQUEST_USE_4 = 4, /* as MENU_REQUEST_USE; nothing asks for it */
    MENU_REQUEST_HAVE = 5, /* carried in front of the player */
    MENU_REQUEST_COLLAR_FIRST = 6, /* the item takes the first or the second place of the familiars */
    MENU_REQUEST_COLLAR_SECOND = 7,
    MENU_REQUEST_RETURN = 8, /* the familiar is called or sent back */
    MENU_REQUEST_FREE = 9, /* as MENU_REQUEST_RETURN */
    MENU_REQUEST_FUSE = 10,
    MENU_REQUEST_COMMAND = 12, /* subject holds familiar_slot, the place of the familiar, not an item */
    MENU_REQUEST_EAT = 14, /* nothing asks for it */
    MENU_REQUEST_CLEAR_ONLY = 15, /* Clear the pending request without starting an action. */
    MENU_REQUEST_HEAT_UP = 16, /* an egg is hatched */
    MENU_REQUEST_PICK_UP = 17,
    MENU_REQUEST_PUT_IN = 18,
    MENU_REQUEST_FLOOR_EXIT = 19, /* the question at the elevator or at another way out was answered with yes */
    MENU_REQUEST_USE_ON_ITEM = 20, /* an item that asks for a second one */
    MENU_REQUEST_GIVE = 21 /* to a familiar */
};

/* argument, and action_param of the actor, when the menu is opened for the player and not for a familiar. */
#define MENU_ACTOR_PLAYER 2
extern DungeonMenuAction dungeon_menu_action_state;

/* The menu stores its subject, second item and request in a separate selection record. */
typedef struct DungeonMenuItemSelection {
    /* UNION: request 12 passes the slot of a familiar to process_dungeon_menu_selection; the item requests pass an item, and
     * request 19 passes 0. */
    union {
        struct DungeonItemEntry *item;
        s32 familiar_slot;
    } subject;
    struct DungeonItemEntry *secondary_item;
    s32 request; /* enum DungeonMenuRequest */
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

/* The item view keeps the three child nodes and their auxiliary panels. */
typedef struct ItemViewBody {
    struct ObjectNodeHeader *owner; /* node the view was opened for, or null */
    char *item_text;
    char *original_text;
    s32 child_index;
    s32 return_list_position;
    s32 item_category;
    s32 view_mode; /* ItemViewMode */
    s32 item_index;
    struct ObjectNodeHeader *children[ITEM_VIEW_CHILD_COUNT];
    struct AnimatedMenuPanelNode *panels[3];
} ItemViewBody;

void set_item_data_from_lookup(ItemViewBody *view, struct DungeonItemEntry *descriptor, char *item_text);
void release_item_view_children(ItemViewBody *view);
void release_entity_and_flag_removal(ItemViewBody *view);

void clear_dungeon_menu_flag(void);
void set_menu_display_flag_unless_switched_off(void);

extern u8 menu_cursor_marker_widget_resource[9];
#endif
