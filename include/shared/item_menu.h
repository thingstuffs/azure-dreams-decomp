#ifndef SHARED_ITEM_MENU_H
#define SHARED_ITEM_MENU_H
#include "common.h"
#include "shared/timed_stream.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "slus/display_commands.h"

struct DungeonItemEntry;

/* Town item-menu scene request words rooted at item_menu_scene_state.
 * The selected callback saves the item for the selection object and chooses phase 3, 5 or 7. */
typedef struct ItemMenuSceneState {
    struct DungeonItemEntry *item;
    int unk4;
    int phase;
} ItemMenuSceneState;

/* Sixteen-byte display block copied from display_block_defaults. A menu head and each of its parts
 * (rebuild_pointer_pool bank B) own one: update_item_menu_selection stores item_menu_page_indicator_flash_color
 * in the colour word and fade_color_to_gray eases it toward grey; x and y are screen offsets. */
typedef struct ItemMenuDisplayBlock {
    SpriteColor color; /* packed red/green/blue/code word */
    short scale_x; /* draw_tinted_node_sprites scales the parts of a head by these (ScaleMatrix) */
    short scale_y; /* 0..0x1000 opening ramp written by update_item_menu_open_ramp; handler objects start at 0x1000 */
    short x; /* horizontal screen offset */
    short y; /* vertical screen offset */
    short depth;
    unsigned char type; /* release_monster_status_entries dispatches removal on this byte */
    unsigned char order; /* added to the place in the ordering table: the head's and the part's add up; the initializers set 4 */
} ItemMenuDisplayBlock;

/* ItemMenuDisplayBlock.type tells the status panel how to release a part handler. */
enum MenuPartTextType {
    MENU_PART_NO_OWNED_TEXT = 0, /* The part has no text object for the cleanup loop to release */
    MENU_PART_PARSED_STRING = 1, /* Mark the parsed string for removal when the panel releases the part */
    MENU_PART_LABEL_GLYPHS = 2, /* Mark the label glyphs for removal if the part has a handler */
};

/* ItemMenuDisplayBlock.order contributes to the ordering table index for a drawn part. */
enum MenuDisplayOrder {
    MENU_DISPLAY_ORDER_DEFAULT = 4, /* Standard menu blocks add this offset to the ordering table index */
    MENU_DISPLAY_ORDER_CATALOG = 8, /* The catalog head adds a larger offset when drawing its parts */
};
typedef ItemMenuDisplayBlock ItemMenuPartPosition;

/* UNION: the routines that set up a menu copy the default block in as four words and then set or link its fields
 * (configure_storage_display_blocks). draw_tinted_node_sprites reads one node block through fields (x, y, depth, scales,
 * order) and its colour through words[0], and copies the child block into its work area as four words before reading
 * fields of that copy. */
typedef union MenuDisplayBlock {
    s32 words[4];
    ItemMenuDisplayBlock fields;
} MenuDisplayBlock;

/* Item menu heads and parts use the same three-word display vector.
 * draw_tinted_node_sprites takes the first three halfwords as rotation
 * angles and the last three as signed offsets. */
/* UNION: init_storage_display_links and the other routines that set up a menu part copy the three default words
 * and then set single halves. draw_tinted_node_sprites loads the words and takes their halves. settle_selection_menu_row_rotations
 * lowers rotation_y of a vector and reads the same angle as the upper half of the first word. */
typedef union StorageVector {
    DisplayPositionWords words;
    struct {
        s16 rotation_x;
        s16 rotation_y;
        s16 rotation_z;
        s16 offset_x;
        s16 offset_y;
        s16 offset_z;
    } position;
} StorageVector;
typedef StorageVector ItemMenuDisplayPosition;

/* One item-menu display part (rebuild_pointer_pool bank A, 16-byte records). The item-menu object
 * keeps a pointer to an array of 40 part pointers (allocated by try_alloc_item_menu_display_parts):
 * parts 0-3 are the panel slots, 4 and 5 the selection cursor pair, 6-35 the item rows,
 * 38 and 39 the side indicators. */
typedef struct ItemMenuPart {
    void *handler; /* what the part draws: slot handler data, the panel packet, an item label object or indicator data; null hides it */
    ItemMenuPartPosition *position;
    ItemMenuDisplayPosition *vector; /* shared display vector; try_alloc_item_menu_display_parts points every part at the object's */
    struct ItemMenuPart *next; /* draw chain built by link_item_menu_object_entries */
} ItemMenuPart;

/* The item-menu state that owns an item-menu object (the payload of the node create_item_menu_object allocates).
 * release_item_menu_object hands its three leading words to the cleanup of the child object, the display controller and
 * the widget. */
typedef struct ItemMenuState {
    struct ItemMenuObjectNode *menu_object; /* item-menu object node from create_item_menu_child_object */
    ObjectNodeHeader *display_controller; /* selected-entry display controller, or null */
    ObjectNodeHeader *number_widget; /* create_floating_number_widget result; release_item_menu_object replaces its update callback */
    unsigned char pad_0C[0x4];
    int page; /* current page of ten entries */
    int last_page; /* (count - 1) / 10 */
    int position; /* selected entry index */
    int count; /* entry count */
    struct DungeonItemEntry **entries; /* listed item records: the game state's town item list */
    unsigned char pad_24[0x50];
    ObjectNodeHeader **list_head; /* list the menu node was linked into, or null */
} ItemMenuState;

/* Head of a menu's chain of parts, which the menu's node addresses as its sprite part (node->sprite): its display block
 * and position place the whole chain (init_item_menu_linked_blocks), and each part has a position of its own.
 * draw_tinted_node_sprites walks head and parts as MenuDisplayNode. */
typedef struct ItemMenuDisplayLinks {
    void *draw_commands; /* null: the head itself draws nothing */
    ItemMenuDisplayBlock *display;
    ItemMenuDisplayPosition *position;
    ItemMenuPart *next; /* the first part of the chain */
} ItemMenuDisplayLinks;

/* Head of a list of menu rows that swings open: the town's item menu list and the dungeon's paged item menu begin with
 * it, and init_item_menu_list_position sets where both start and how far they move. The list moves a quarter of the
 * distance with each opening tick; the cursor goes from the previous to the selected row while the progress reaches the
 * duration (the town's list sets both rows to the new one, so its cursor jumps). */
typedef struct ItemMenuListMotion {
    void (*callback)(); /* town: called with the list; dungeon: with the menu, its position and its display links */
    s32 row_transition_duration;
    s32 row_transition_progress;
    s16 initial_x;
    s16 initial_y;
    s16 initial_depth;
    u8 pad_12[2];
    s16 distance_x;
    s16 distance_y;
    s16 distance_depth;
    u8 pad_1A[2];
    s32 selected_row;
    s32 previous_row;
    s32 opening_ticks;
    s32 entry_count;
} ItemMenuListMotion;

/* Item-menu object: the payload of the node create_item_menu_child_object allocates. */
typedef struct ItemMenuObject {
    /* 0x00 */ ItemMenuState *menu; /* owning menu's state (owner node + 0x20) */
    /* 0x04 */ void (*saved_update)(struct ItemMenuObject *); /* Update callback saved while retrying creation of the selected item's
                                        * display. */
    /* 0x08 */ int open_step; /* opening ramp step, 0..6 (update_item_menu_open_ramp) */
    /* 0x0C */ int repeat_delay; /* held-direction repeat counter */
    /* 0x10 */ int enabled;
    /* 0x14 */ unsigned int page_flags; /* bit 0: no next page, bit 1: no previous page */
    /* 0x18 */ ObjectNodeHeader *owner; /* the owning node; menu is its body */
    /* 0x1C */ FrameState cursor; /* selection cursor colour stream */
    /* 0x28 */ PanelRectangleCommands panel; /* two-colour panel packet (init_item_menu_panel_rectangle) */
    /* 0x70 */ MenuDisplayBlock display;
    /* 0x80 */ ItemMenuDisplayPosition display_position;
    /* 0x8C */ ItemMenuDisplayPosition part_vector; /* shared by all parts (ItemMenuPart.vector) */
    /* 0x98 */ ItemMenuDisplayLinks links; /* node->sprite */
    /* 0xA8 */ ItemMenuPart **parts; /* 40 part pointers */
    /* 0xAC */ void *allocations[8]; /* null-terminated buffer list (release_null_terminated_entries): part table, part banks, position banks */
} ItemMenuObject;

typedef struct ItemMenuObjectNode {
    ObjectNodeHeader header;
    ItemMenuObject menu;
} ItemMenuObjectNode;

/* The node that carries an item-menu object; callbacks receive the payload. */
#define ITEM_MENU_OBJECT_NODE(object) ((ItemMenuObjectNode *)((unsigned char *)(object) - sizeof(ObjectNodeHeader)))

/* These levels give an unhighlighted menu row its base color. */
enum MenuRowTint {
    MENU_ROW_IDLE_BLUE = 0x60, /* Blue starts here and rises as the row is highlighted */
    MENU_ROW_IDLE_RED_GREEN = 0x68, /* Red and green start here and rise together as the row is highlighted */
};

/* These indices locate the two columns and their controls in ItemMenuObject.parts and MenuPanelState.parts. */
enum ItemPart {
    ITEM_PART_LEFT_FRAME = 0, /* The first column draws the shared slot frame */
    ITEM_PART_RIGHT_FRAME = 1, /* The second column draws the same frame one column to the right */
    ITEM_PART_LEFT_PANEL = 2, /* Rectangle behind the left column */
    ITEM_PART_RIGHT_PANEL = 3, /* The second rectangle backs the right column */
    ITEM_PART_CURSOR = 4, /* The main cursor, which follows the selection */
    ITEM_PART_SECOND_CURSOR = 5, /* The secondary cursor follows the main cursor at a fixed offset */
    ITEM_PART_ICON_BASE = 6, /* The item icons start here, one per visible entry */
    ITEM_PART_NAME_BASE = 16, /* First item name */
    ITEM_PART_LABEL_BASE = 26, /* First of the additional item labels */
    ITEM_PART_R2_MARKER = 36, /* Mark at the familiar of R2, used in the dungeon only */
    ITEM_PART_LABELS_END = 36, /* The part after the last label */
    ITEM_PART_L2_MARKER = 37, /* Mark at the familiar of L2, used in the dungeon only */
    ITEM_PART_PREVIOUS_PAGE = 38, /* The left arrow appears when an earlier item page is available */
    ITEM_PART_NEXT_PAGE = 39, /* The right arrow appears when a later item page is available */
    ITEM_PART_COUNT = 40, /* The part pool and vector list use this size, which also ends the draw order */
};

/* Entries per page in the dungeon and town item lists. */
/* Use two columns of five items for page boundaries, row selection and cursor placement */
#define ITEM_MENU_PAGE_SIZE 10

/* The item menu draw order includes a terminating index after all its parts. */
#define ITEM_PART_ORDER_LENGTH 41 /* Reserve one index per part and one for the end marker */

#define ITEM_PART_DRAW_ORDER \
    ITEM_PART_LEFT_PANEL, ITEM_PART_RIGHT_PANEL, ITEM_PART_LEFT_FRAME, ITEM_PART_RIGHT_FRAME, \
    ITEM_PART_PREVIOUS_PAGE, ITEM_PART_NEXT_PAGE, ITEM_PART_SECOND_CURSOR, \
    ITEM_PART_NAME_BASE, 17, 18, 19, 20, 21, 22, 23, 24, 25, \
    ITEM_PART_ICON_BASE, 7, 8, 9, 10, 11, 12, 13, 14, 15, \
    ITEM_PART_LABEL_BASE, 27, 28, 29, 30, 31, 32, 33, 34, 35, \
    ITEM_PART_R2_MARKER, ITEM_PART_L2_MARKER, ITEM_PART_CURSOR, ITEM_PART_COUNT

/* Indices of the cursor pair in the item menu part array. */
#define ITEM_PART_PANELS_END 4 /* The part after the last panel */

#endif
