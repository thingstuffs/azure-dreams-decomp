#ifndef SHARED_ITEM_MENU_H
#define SHARED_ITEM_MENU_H
#include "common.h"
#include "shared/timed_stream.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "slus/display_commands.h"

struct DungeonItemEntry;



/* Three-word item-menu scene state rooted at D_80110EB8. */
/* Town item-menu scene request words rooted at item_menu_scene_state.
 * The selected callback saves the item for the selection object and chooses phase 3, 5 or 7. */
typedef struct ItemMenuSceneState {
    struct DungeonItemEntry *item;
    int unk4;
    int phase;
} ItemMenuSceneState;

/* The delay callback and the cursor transition use the same display payload.
 * Its complete access view and callback declarations live in the shop header. */

/* Signed flag word at +0x1C of the shop record. */

/* Sixteen-byte display block copied from display_block_defaults. A menu head and each of its parts
 * (rebuild_pointer_pool bank B) own one: update_item_menu_selection stores item_menu_page_indicator_flash_color
 * in the colour word and fade_color_to_gray eases it toward grey; x and y are screen offsets. */
typedef struct ItemMenuDisplayBlock {
    SpriteColor color; /* packed red/green/blue/code word */
    short scale_x;
    short ramp; /* 0..0x1000 opening ramp written by advance_item_menu_open_ramp; handler objects start at 0x1000 */
    short x; /* horizontal screen offset */
    short y; /* vertical screen offset */
    short depth;
    unsigned char type; /* release_monster_status_entries dispatches removal on this byte */
    unsigned char mode; /* the initializers start it at 4 */
} ItemMenuDisplayBlock;
typedef ItemMenuDisplayBlock ItemMenuPartPosition;

/* UNION: configure_storage_display_blocks copies the default block in as words and then links the same block
 * as the display record its sprite draws. */
typedef union StorageDisplayBlock {
    int words[4];
    ItemMenuDisplayBlock display;
    SpriteColor color; /* The fade steps update the first display word by channel. */
} StorageDisplayBlock;

/* Item menu heads and parts use the same three-word display vector.
 * draw_tinted_node_sprites takes the first three halfwords as rotation
 * angles and the last three as signed offsets. */
/* UNION: initialize_storage_display_links, initialize_entity_display_parts and initialize_item_menu_linked_blocks copy three template words and set the signed low half of the third word. Both storage factories register their embedded links as the node sprite. draw_tinted_node_sprites loads the same word at 0x8004C41C and uses its signed low half at 0x8004C444 in the Y translation. */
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
 * keeps a pointer to an array of 40 part pointers (allocated by load_actor_display_resource):
 * parts 0-3 are the panel slots, 4 and 5 the selection cursor pair, 6-35 the item rows,
 * 38 and 39 the side indicators. */
typedef struct ItemMenuPart {
    void *handler; /* what the part draws: slot handler data, the panel packet, an item label object or indicator data; null hides it */
    ItemMenuPartPosition *position;
    ItemMenuDisplayPosition *vector; /* shared display vector; load_actor_display_resource points every part at the object's */
    struct ItemMenuPart *next; /* draw chain built by link_item_menu_object_entries */
} ItemMenuPart;

/* The item-menu state that owns an item-menu object (the payload of the node
 * create_item_menu_object allocates). start_item_menu_object_processing passes its three leading words to the menu
 * reset and child-release handlers. */
typedef struct ItemMenuState {
    struct ItemMenuObjectNode *menu_object; /* item-menu object node from create_item_menu_child_object */
    ObjectNodeHeader *display_controller; /* selected-entry display controller, or null */
    ObjectNodeHeader *dual_buffer_object; /* create_floating_number_widget result; release_item_menu_object replaces its update callback */
    unsigned char pad_0C[0x4];
    int page; /* current page of ten entries */
    int last_page; /* (count - 1) / 10 */
    int position; /* selected entry index */
    int count; /* entry count */
    struct DungeonItemEntry **entries; /* listed item records: the game state's town item list */
    unsigned char pad_24[0x50];
    ObjectNodeHeader **list_head; /* list the menu node was linked into, or null */
} ItemMenuState;

/* Node whose payload is an ItemMenuState (create_item_menu_object). */
typedef struct ItemMenuStateNode {
    ObjectNodeHeader header;
    ItemMenuState state;
} ItemMenuStateNode;

/* Link block the item-menu object's node addresses as its sprite part (node->sprite); it points at
 * the object's display block and display position (initialize_item_menu_linked_blocks). */
typedef struct ItemMenuDisplayLinks {
    int draw_commands;
    ItemMenuDisplayBlock *display;
    ItemMenuDisplayPosition *position;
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
    /* 0x18 */ ItemMenuStateNode *owner; /* owning menu node */
    /* 0x1C */ FrameState cursor; /* selection cursor colour stream */
    /* 0x28 */ PanelRectangleCommands panel; /* two-colour panel packet (initialize_item_menu_panel_rectangle) */
    /* 0x70 */ StorageDisplayBlock display;
    /* 0x80 */ ItemMenuDisplayPosition display_position;
    /* 0x8C */ ItemMenuDisplayPosition part_vector; /* shared by all parts (ItemMenuPart.vector) */
    /* 0x98 */ ItemMenuDisplayLinks links; /* node->sprite */
    /* 0xA4 */ ItemMenuPart *chain; /* head of the part draw chain */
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
