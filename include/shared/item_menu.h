#ifndef SHARED_ITEM_MENU_H
#define SHARED_ITEM_MENU_H
#include "common.h"
#include "shared/timed_stream.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"

struct DungeonItemEntry;


/* Exact access views shared across registered binary consumers. */
/* Three signed parameters passed to the item-menu lifecycle handlers. */
/* Leading work words of an item-menu object allocated by create_item_menu_object.
 * start_item_menu_object_processing passes them to the menu reset and child-release handlers. */
typedef struct ItemMenuParameters {
    struct ItemMenuObjectNode *menu_object; /* primary menu object header passed to the retirement/reset handler */
    ObjectNodeHeader *display_controller; /* display controller header scheduled for linked-entry release, or zero */
    ObjectNodeHeader *dual_buffer_object; /* auxiliary display object whose update callback is replaced for completion */
} ItemMenuParameters;

/* Three-word item-menu scene state rooted at D_80110EB8. */
/* Town item-menu scene request words rooted at item_menu_scene_state.
 * The state-selection wrappers store the request value and select phases 3, 5 or 7. */
typedef struct ItemMenuSceneState {
    int unk0;
    int unk4;
    int unk8; /* menu scene phase; the request wrappers set 3, 5 or 7 */
} ItemMenuSceneState;

/* The delay callback and the cursor transition use the same display payload.
 * Its complete access view and callback declarations live in the shop header. */
typedef struct ItemMenuTransition ItemMenuDelayState;

/* Signed flag word at +0x1C of the shop record. */

/* Second 16-byte record of one item-menu display part (rebuild_pointer_pool bank B).
 * Word +0 is the part's packed colour word (update_item_menu_selection stores item_menu_page_indicator_flash_color there and
 * fade_color_to_gray eases it toward grey); x/y are the part's screen offsets. */
typedef struct ItemMenuPartPosition {
    SpriteColor color; /* packed red/green/blue/code word */
    unsigned char pad_04[0x4];
    short x; /* horizontal screen offset */
    short y; /* vertical screen offset */
    short depth; /* third coordinate stored by initialize_positioned_display_templates */
    unsigned char type; /* release_monster_status_entries dispatches removal on this byte */
    unsigned char mode; /* the positioned template starts in mode 4 */
} ItemMenuPartPosition;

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
 * create_item_menu_object allocates; ItemMenuParameters views the same three leading words). */
typedef struct ItemMenuState {
    struct ItemMenuObjectNode *menu_object; /* item-menu object node from create_item_menu_child_object */
    ObjectNodeHeader *display_controller; /* selected-entry display controller, or null */
    void *dual_buffer_object; /* create_floating_number_widget result */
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

/* 16-byte display block copied from display_block_defaults; initialize_item_menu_linked_blocks then
 * sets x/y to -60, depth to 0x200 and mode to 4. */
typedef struct ItemMenuDisplayBlock {
    int packed_color;
    short scale_x;
    short ramp; /* 0..0x1000 opening ramp written by advance_item_menu_open_ramp; handler objects start at 0x1000 */
    short x;
    short y;
    short depth;
    unsigned char unk_0E;
    unsigned char mode;
} ItemMenuDisplayBlock;

/* Link block the item-menu object's node addresses as its sprite part (node->sprite); it points at
 * the object's display block and display position (initialize_item_menu_linked_blocks). */
typedef struct ItemMenuDisplayLinks {
    int unk_00;
    ItemMenuDisplayBlock *display;
    ItemMenuDisplayPosition *position;
} ItemMenuDisplayLinks;

/* Item-menu object: the payload of the node create_item_menu_child_object allocates. */
typedef struct ItemMenuObject {
    /* 0x00 */ ItemMenuState *menu; /* owning menu's state (owner node + 0x20) */
    /* 0x04 */ void *saved_update; /* node update callback saved while the selected-entry check runs */
    /* 0x08 */ int open_step; /* opening ramp step, 0..6 (advance_item_menu_open_ramp) */
    /* 0x0C */ int repeat_delay; /* held-direction repeat counter */
    /* 0x10 */ int enabled;
    /* 0x14 */ unsigned int page_flags; /* bit 0: no next page, bit 1: no previous page */
    /* 0x18 */ ItemMenuStateNode *owner; /* owning menu node */
    /* 0x1C */ FrameState cursor; /* selection cursor colour stream */
    /* 0x28 */ unsigned char panel[0x48]; /* two-colour panel packet (initialize_item_menu_panel_rectangle) */
    /* 0x70 */ ItemMenuDisplayBlock display;
    /* 0x80 */ ItemMenuDisplayPosition display_position;
    /* 0x8C */ ItemMenuDisplayPosition part_vector; /* shared by all parts (ItemMenuPart.vector) */
    /* 0x98 */ ItemMenuDisplayLinks links; /* node->sprite */
    /* 0xA4 */ ItemMenuPart *chain; /* head of the part draw chain */
    /* 0xA8 */ ItemMenuPart **parts; /* 40 part pointers */
    /* 0xAC */ unsigned short *allocations[8]; /* null-terminated buffer list (release_null_terminated_entries): part table, part banks, position banks */
} ItemMenuObject;

/* Node whose payload is an ItemMenuObject (create_item_menu_child_object). */
typedef struct ItemMenuObjectNode {
    ObjectNodeHeader header;
    ItemMenuObject menu;
} ItemMenuObjectNode;

/* The node that carries an item-menu object; callbacks receive the payload. */
#define ITEM_MENU_OBJECT_NODE(object) ((ItemMenuObjectNode *)((unsigned char *)(object) - sizeof(ObjectNodeHeader)))

#endif
