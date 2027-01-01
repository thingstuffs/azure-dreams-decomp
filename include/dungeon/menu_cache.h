#ifndef DUNGEON_MENU_CACHE_H
#define DUNGEON_MENU_CACHE_H

#include "common.h"

#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/item_menu.h"
#include "shared/resident_resources.h"
#include "shared/sprite_part_command.h"
#include "town/shop/object.h"

static inline s32 fade_cached_menu_highlight(s32 shade) {
    return shade ? shade - 1 : shade;
}

static inline s32 brighten_cached_menu_highlight(s32 shade, s32 frames, s32 tick) {
    return shade + (8 - shade) / (frames - tick + 1);
}

/* The familiar the player keeps in the slot, or null. */
static inline ActorRecord *get_cached_player_familiar(s32 slot) {
    return primary_actor_record->tail.player.familiars[slot];
}

s32 get_menu_actor_index(struct ActorRecord *actor);
struct ActorRecord *get_menu_actor(s32 index);
s32 get_menu_actor_mask(void);
s32 list_menu_actor_records(struct ActorRecord **records, s32 include_primary);
s32 list_menu_actor_records_with_primary(struct ActorRecord **records);
s32 list_menu_linked_actor_records(struct ActorRecord **records);
s32 get_familiar_menu_state_mask(void);
s32 count_unlocked_familiar_slots(void);

s32 prepare_menu_entries(ShopFirstCallbackObject *status, s32 count);
ItemMenuPart *link_menu_entries(ItemMenuPart **entries);
void init_menu_entry(ShopFirstCallbackObject *status, ActorRecord *actor, s32 slot_index, s32 x, s32 y, s32 z);
void invoke_menu_callback(ShopFirstCallbackObject *state);
struct MenuDisplayNode;
ObjectNodeHeader *create_menu_entry_object(ActorRecord *actor, s32 slot_index, s32 x, s32 y, s32 z);
void release_menu_entry_object(ObjectNodeHeader *entry);
ObjectNodeHeader *create_menu_pair(ObjectNodeHeader *owner, s32 position, s32 mode);
ObjectNodeHeader *create_menu_pair_default(ObjectNodeHeader *owner, s32 position);

/* Body of the menu pair node; its item and storage panels reach it through their owner. */
typedef struct CachedItemList {
    ObjectNodeHeader *owner;
    ObjectNodeHeader *panels[2];
    DungeonItemEntry **entries;
    DungeonItemEntry *floor_entry; /* A ground item or a trap under the player */
    DungeonItemEntry *held_item;
    s32 position;
    s32 count;
    s32 page;
    s32 last_page;
    s32 excluded_count;
    s32 active_panel;
    s32 selecting_second_item;
    s32 mode;
} CachedItemList;

/* A retry returns zero while waiting, one on success, or the allocated node address. */
typedef ObjectNodeHeader *CachedMenuRetryResult;

/* The body of the node that allocates the 40 display parts. */
typedef struct MenuPanelState {
    void (*saved_update)(struct MenuPanelState *panel);
    CachedMenuRetryResult (*resume)(struct MenuPanelState *display);
    s32 opening_step;
    s32 repeat_delay;
    s32 enabled;
    ObjectNodeHeader *owner;
    CachedItemList *list;
    s32 visible_count;
    s32 last_visible_page;
    FrameState cursor;
    PanelRectangleCommands panel; /* two-colour panel packet */
    MenuDisplayBlock display;
    ItemMenuDisplayPosition display_position;
    ItemMenuDisplayPosition part_common;
    ItemMenuDisplayLinks links;
    ItemMenuPart **parts;
    void *part_resources[8]; /* part table, three banks of parts, three of places and the 0 that ends the list */
} MenuPanelState;

ObjectNodeHeader *create_item_display(ObjectNodeHeader *owner);
ObjectNodeHeader *create_open_item_display(ObjectNodeHeader *owner);
void update_item_page_turn_indicators(MenuPanelState *display);
CachedMenuRetryResult retry_item_pair_open(MenuPanelState *display);
CachedMenuRetryResult open_item_display_selection_action(MenuPanelState *display);
void update_item_display_resume(MenuPanelState *display);
void confirm_item_selection(MenuPanelState *display);
void poll_item_display_input(MenuPanelState *display);
void cancel_item_selection(MenuPanelState *display);
void populate_item_page_text(MenuPanelState *display);
void mark_assigned_familiars_on_item_page(ItemMenuPart **parts, MenuPanelState *display);
void refresh_item_cursor_pair(MenuPanelState *panel);
void init_item_parts(MenuPanelState *panel);

void populate_item_labels(ItemMenuPart **parts, MenuPanelState *display);
void position_item_cursors(MenuPanelState *display);
void populate_item_icons(MenuPanelState *display);
void refresh_item_page(MenuPanelState *display);
void redraw_item_selection(MenuPanelState *display);
void init_item_list_panel(MenuPanelState *display, ObjectNodeHeader *owner);
void configure_item_display(MenuPanelState *display, ObjectNodeHeader *owner);
s32 prepare_item_parts(MenuPanelState *display, s32 count);
ItemMenuPart *link_item_display_entries(ItemMenuPart **entries);

void refresh_item_cursor_graphics(MenuPanelState *panel);
void resume_item_display(ObjectNodeHeader *node);
void update_item_panel_and_poll_input(MenuPanelState *panel);
void update_menu_panel_scale(MenuPanelState *panel);

extern const u8 menu_entry_link_table[];

/* get_menu_actor_index identifies a familiar by its current or replaced player slot. */
enum MenuActorIndex {
    MENU_ACTOR_R2_FAMILIAR = 0, /* R2 selects the familiar in the red collar slot */
    MENU_ACTOR_L2_FAMILIAR = 1, /* L2 selects the familiar in the blue collar slot */
    MENU_ACTOR_NO_FAMILIAR_SLOT = 2, /* The actor is in neither slot */
};

/* get_menu_actor_mask reports which player familiar slots are occupied. */
enum MenuActorMask {
    MENU_ACTOR_MASK_EMPTY = 0, /* Neither slot holds a familiar */
    MENU_ACTOR_MASK_R2 = 1, /* The R2 slot holds a familiar */
    MENU_ACTOR_MASK_L2 = 2, /* The L2 slot is occupied */
    MENU_ACTOR_MASK_BOTH = 3, /* Both slots are occupied, allowing the fusion preview */
};

#endif
