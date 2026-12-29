#ifndef DUNGEON_MENU_CACHE_CLOSE_H
#define DUNGEON_MENU_CACHE_CLOSE_H

#include "dungeon/menu_cache.h"
#include "engine/effect.h"
#include "shared/sprite_part_command.h"
#include "slus/display_commands.h"
#include "town/shop/storage_menu.h"

/* Shared leading owner link in the linked-actor and familiar prompt bodies. */
typedef struct CachedMenuOwnerLink {
    u8 pad_00[4];
    ObjectNodeHeader *owner;
} CachedMenuOwnerLink;

static inline ObjectNodeHeader *remove_menu_and_get_owner(ObjectNodeHeader *node,
                                                       ObjectNodeHeader *const *owner_slot)
{
    s32 pending = object_flag_block.flags;
    ObjectNodeHeader *owner;

    node->flags |= NODE_REMOVE;
    owner = *owner_slot;
    object_flag_block.flags = pending | OBJECT_REMOVE_PENDING;
    return owner;
}


/* The fusion constructor owns the two display nodes and the result node. */
typedef struct CachedFusionMenu {
    FamiliarRecord actor_preview; /* the creature that the fusion would give: the part of an actor before its action handler */
    ObjectNodeHeader *owner;
    ObjectNodeHeader *actor_choice;
    ObjectNodeHeader *confirmation_panel;
    ObjectNodeHeader *indicator_node;
} CachedFusionMenu;

typedef struct CachedItemActionMenu {
    ObjectNodeHeader *owner;
    u8 pad_04[4];
    DungeonItemEntry *selected_item;
    DungeonItemEntry *held_item;
    s32 selected_slot;
} CachedItemActionMenu;


void release_fusion_children(CachedFusionMenu *menu);
void *ensure_fusion_close(CachedFusionMenu *menu);
void start_fusion_close(CachedFusionMenu *menu);
void finish_fusion_cleanup(CachedFusionMenu *menu);

void queue_action_cleanup_message(CachedItemActionMenu *menu);
ObjectNodeHeader *release_action_node(ObjectNodeHeader *node);
void *ensure_action_close(CachedItemActionMenu *menu);
void start_action_close(CachedItemActionMenu *menu);
void close_item_action_menus(ObjectNodeHeader *node);
ObjectNodeHeader *release_menu_pair_node(ObjectNodeHeader *node);
void *ensure_menu_pair_close(CachedItemList *list);
void start_menu_pair_close(CachedItemList *list);
void finish_menu_pair_cleanup(ObjectNodeHeader *node);
void poll_action_notice_cancel(CachedItemActionMenu *body);
void poll_cached_action_owner_cancel(CachedItemActionMenu *menu);
void check_action_close_signal(CachedItemActionMenu *menu);
void schedule_action_menu_close(ObjectNodeHeader *node);

extern char item_action_nothing_found_notice[];
void show_cached_action_unavailable(void);
void poll_item_action_confirmation(CachedItemActionMenu *menu);
void initialize_item_action(CachedItemActionMenu *menu, ObjectNodeHeader *owner);
ObjectNodeHeader *create_item_action_dialog(ObjectNodeHeader *owner, s32 unused_item_index);
ObjectNodeHeader *open_cached_inventory_or_dialog(ObjectNodeHeader *owner, s32 index);
void poll_item_action_notice(CachedItemActionMenu *menu);
ObjectNodeHeader *create_cached_elevator_notice(ObjectNodeHeader *unused_owner, s32 unused_argument);

/* The rectangle builder writes a pair of primitives and a closing command. */
typedef struct CachedStoragePanelPacket {
    PanelRectangleCommands commands;
} CachedStoragePanelPacket;

typedef struct CachedStoragePanel {
    FrameState cursor;
    s32 extra_entry_count;
    s32 regular_entry_count;
    s32 repeat_ticks;
    s32 enabled;
    s32 selected_extra_index;
    CachedStoragePanelPacket packet;
    DungeonItemEntry *extra_entries[2];
    MenuDisplayBlock display;
    ItemMenuDisplayPosition position;
    ItemMenuDisplayPosition part_common;
    ItemMenuDisplayLinks links;
    ItemMenuPart **parts;
    void *resources[8];
    ObjectNodeHeader *owner;
    CachedItemList *list;
    void (*saved_update)();
    CachedMenuRetryResult (*resume)(struct CachedStoragePanel *panel);
} CachedStoragePanel;

void initialize_storage_parts(CachedStoragePanel *panel);
void handle_storage_panel_input(CachedStoragePanel *panel);
void poll_storage_panel_input(CachedStoragePanel *panel);
void confirm_storage_selection(CachedStoragePanel *panel);
void cancel_storage_selection(CachedStoragePanel *panel);
void locate_storage_cursor(CachedStoragePanel *panel);
struct RECT;
void initialize_storage_rectangle(CachedStoragePanelPacket *packet, s32 height_index);

ItemMenuPart *link_storage_display_entries(ItemMenuPart **entries);
void configure_storage_display_blocks(ItemMenuDisplayLinks *links, MenuDisplayBlock *primary,
                                             ItemMenuDisplayPosition *secondary);
void initialize_storage_item_selection(CachedStoragePanel *panel, ObjectNodeHeader *owner);
void configure_storage_panel(CachedStoragePanel *panel, ObjectNodeHeader *owner);
s32 prepare_storage_parts(CachedStoragePanel *panel, s32 count);

void release_storage_components(CachedStoragePanel *panel);
ObjectNodeHeader *release_item_display(ObjectNodeHeader *node);
ObjectNodeHeader *release_storage_display(ObjectNodeHeader *node);
void release_menu_pair_active_panel(ObjectNodeHeader *node);
void release_menu_pair_and_queue_message(CachedItemList *body);

void schedule_menu_pair_close(ObjectNodeHeader *node);
extern SpritePartCommand cached_fixed_cursor[];
extern SpritePartCommand cached_storage_one_row_frame[];
extern SpritePartCommand cached_storage_two_row_frame[];

void refresh_storage_cursor(CachedStoragePanel *panel);
void populate_storage_panel_rows(CachedStoragePanel *panel);
void refresh_storage_panel(CachedStoragePanel *panel);
void resume_storage_display(ObjectNodeHeader *node);
void resume_menu_pair_panel(ObjectNodeHeader *node);
void resume_menu_pair_for_second_item(ObjectNodeHeader *node);
s32 is_familiar_item(const DungeonItemEntry *item);
extern char cached_use_on_item_prompt[];

void initialize_menu_pair(CachedItemList *list, s32 position,
                                 ObjectNodeHeader *owner, s32 mode);
s32 create_cached_pair_panel(CachedItemList *list);
s32 reopen_cached_pair_panel(CachedItemList *list);
s32 reopen_menu_pair(ObjectNodeHeader *node);
ObjectNodeHeader *create_storage_display_node(ObjectNodeHeader *owner);
CachedMenuRetryResult try_storage_panel_reopen(CachedStoragePanel *panel);
CachedMenuRetryResult open_storage_selection_action(CachedStoragePanel *panel);
void advance_storage_panel_resume(CachedStoragePanel *panel);
void reopen_display_from_storage_panel(CachedStoragePanel *panel);

#endif
