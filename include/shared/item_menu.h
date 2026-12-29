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
    short scale_y; /* 0..0x1000 opening ramp written by advance_item_menu_open_ramp; handler objects start at 0x1000 */
    short x; /* horizontal screen offset */
    short y; /* vertical screen offset */
    short depth;
    unsigned char type; /* release_monster_status_entries dispatches removal on this byte */
    unsigned char order; /* added to the place in the ordering table: the head's and the part's add up; the initializers set 4 */
} ItemMenuDisplayBlock;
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
/* UNION: initialize_storage_display_links and the other routines that set up a menu part copy the three default words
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
 * keeps a pointer to an array of 40 part pointers (allocated by allocate_item_menu_display_parts):
 * parts 0-3 are the panel slots, 4 and 5 the selection cursor pair, 6-35 the item rows,
 * 38 and 39 the side indicators. */
typedef struct ItemMenuPart {
    void *handler; /* what the part draws: slot handler data, the panel packet, an item label object or indicator data; null hides it */
    ItemMenuPartPosition *position;
    ItemMenuDisplayPosition *vector; /* shared display vector; allocate_item_menu_display_parts points every part at the object's */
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
 * and position place the whole chain (initialize_item_menu_linked_blocks), and each part has a position of its own.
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
    /* 0x04 */ void (*saved_update)(); /* node update callback saved while the selected-entry check runs */
    /* 0x08 */ int open_step; /* opening ramp step, 0..6 (advance_item_menu_open_ramp) */
    /* 0x0C */ int repeat_delay; /* held-direction repeat counter */
    /* 0x10 */ int enabled;
    /* 0x14 */ unsigned int page_flags; /* bit 0: no next page, bit 1: no previous page */
    /* 0x18 */ ObjectNodeHeader *owner; /* the owning node; menu is its body */
    /* 0x1C */ FrameState cursor; /* selection cursor colour stream */
    /* 0x28 */ PanelRectangleCommands panel; /* two-colour panel packet (initialize_item_menu_panel_rectangle) */
    /* 0x70 */ MenuDisplayBlock display;
    /* 0x80 */ ItemMenuDisplayPosition display_position;
    /* 0x8C */ ItemMenuDisplayPosition part_vector; /* shared by all parts (ItemMenuPart.vector) */
    /* 0x98 */ ItemMenuDisplayLinks links; /* node->sprite */
    /* 0xA8 */ ItemMenuPart **parts; /* 40 part pointers */
    /* 0xAC */ void *allocations[8]; /* null-terminated buffer list (release_null_terminated_entries): part table, part banks, position banks */
} ItemMenuObject;

/* Node whose payload is an ItemMenuObject (create_item_menu_child_object). */
typedef struct ItemMenuObjectNode {
    ObjectNodeHeader header;
    ItemMenuObject menu;
} ItemMenuObjectNode;

/* The node that carries an item-menu object; callbacks receive the payload. */
#define ITEM_MENU_OBJECT_NODE(object) ((ItemMenuObjectNode *)((unsigned char *)(object) - sizeof(ObjectNodeHeader)))

#endif
