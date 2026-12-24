#ifndef DUNGEON_MENU_CACHE_PAGED_H
#define DUNGEON_MENU_CACHE_PAGED_H

#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "shared/object_node.h"
#include "dungeon/menu/state.h"

struct OutlinedGradientCommands;
/* The paged menu allocates 26 draw parts and uses four groups of six rows. */
typedef struct CachedPagedMenu {
    void (*motion_callback)(); /* called with the body, position and display links; the handlers declare what they use */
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
    u8 pad_2C[8];
    s32 repeat_ticks;
    u8 pad_38[4];
    s32 owner_action;
    s32 source_mode;
    s32 item_index;
    s16 actor_index;
    s16 familiar_slot;
    u8 pad_4C[4];
    s32 owner_released;
    u8 entry_ids[8];
    u8 row_highlight[8];
    ObjectNodeHeader *owner;
    struct DungeonItemEntry *item;
    struct OutlinedGradientCommands *panel_packets;
    StorageDisplayBlock display;
    ItemMenuDisplayPosition display_position;
    ItemMenuDisplayPosition part_vectors;
    ItemMenuDisplayLinks links;
    struct ItemMenuPart *draw_chain;
    ItemMenuPart **parts;
    u16 *resources[8];
} CachedPagedMenu;

/* What a menu action returns: zero asks for another try on the next frame, any other value ends the menu.
 * view_paged_item returns the address of the node it opened. */
#define PAGED_MENU_ACTION_DONE 1
typedef s32 (*CachedPagedMenuAction)(CachedPagedMenu *menu);
extern CachedPagedMenuAction cached_paged_menu_actions[19];

void release_paged_menu(CachedPagedMenu *menu);

void cancel_paged_menu(CachedPagedMenu *menu);
struct CachedStoragePanelPacket;
void initialize_cached_compact_panel_rectangle(struct CachedStoragePanelPacket *packet);
void initialize_paged_panel_packets(struct OutlinedGradientCommands *packets);
void initialize_paged_rows(CachedPagedMenu *menu);
void initialize_paged_request(CachedPagedMenu *menu, s32 item_index, s32 selected_row,
                                     ObjectNodeHeader *owner, struct DungeonItemEntry *item,
                                     s32 owner_action, s32 source_mode);
void setup_paged_menu(CachedPagedMenu *menu, s32 item_index, s32 selected_row,
                             ObjectNodeHeader *owner, s32 x, s32 y, struct DungeonItemEntry *item,
                             s32 owner_action, s32 source_mode);
s32 prepare_paged_parts(CachedPagedMenu *menu, s32 count);
ObjectNodeHeader *create_paged_menu_node(ObjectNodeHeader *owner, s32 item_index,
                                               s32 selected_row, s32 x, s32 y,
                                               struct DungeonItemEntry *item, s32 owner_action,
                                               s32 source_mode);
ObjectNodeHeader *open_paged_item_menu(ObjectNodeHeader *owner, s32 item_index,
                                             s32 selected_row, s32 x, s32 y,
                                             struct DungeonItemEntry *item);
ObjectNodeHeader *open_paged_action_item_menu(ObjectNodeHeader *owner, s32 item_index,
                                                    s32 selected_row, s32 x, s32 y,
                                                    struct DungeonItemEntry *item, s32 source_mode);
ObjectNodeHeader *open_paged_item_menu_with_source(ObjectNodeHeader *owner, s32 item_index,
                                                         s32 selected_row, s32 x, s32 y,
                                                         struct DungeonItemEntry *item, s32 source_mode);

s32 dispatch_paged_menu_action(CachedPagedMenu *menu);
void run_paged_menu_action(CachedPagedMenu *menu);
void poll_paged_menu_input(CachedPagedMenu *menu);
void run_paged_menu_input(CachedPagedMenu *menu);
void update_cached_paged_row_motion(CachedPagedMenu *menu);
void advance_paged_menu_opening(CachedPagedMenu *menu, struct ObjectPosition *position,
                                       ItemMenuDisplayLinks *display);
void start_paged_menu_opening(CachedPagedMenu *menu, struct ObjectPosition *position,
                                     ItemMenuDisplayLinks *display);
void style_paged_rows(CachedPagedMenu *menu);

s32 menu_has_familiar(void);
void build_item_action_options(CachedPagedMenu *menu);

struct ActorRecord;
/* The item resolver returns the primary actor or a familiar record. */
void dispatch_paged_owner_resume(CachedPagedMenu *menu);
void close_paged_menu_owner(CachedPagedMenu *menu);
void resume_paged_menu_owner(CachedPagedMenu *menu);
ObjectNodeHeader *release_paged_menu_owner(CachedPagedMenu *menu);
s32 confirm_paged_owner_close(CachedPagedMenu *menu);

s32 view_paged_item(CachedPagedMenu *menu);
s32 request_item_equip(CachedPagedMenu *menu);
s32 request_item_unequip(CachedPagedMenu *menu);
s32 request_item_use(CachedPagedMenu *menu);
s32 request_item_hold(CachedPagedMenu *menu);
s32 request_familiar_slot_change(CachedPagedMenu *menu);
s32 request_familiar_alternate_deployment(CachedPagedMenu *menu);
s32 open_paged_fusion_menu(CachedPagedMenu *menu);
s32 open_paged_party_menu(CachedPagedMenu *menu);
s32 open_paged_linked_actor_menu(CachedPagedMenu *menu);
s32 request_target_item_use(CachedPagedMenu *menu);
s32 request_familiar_deployment(CachedPagedMenu *menu);
s32 request_item_registration_mode_two(CachedPagedMenu *menu);
s32 request_item_registration_mode_one(CachedPagedMenu *menu);
s32 request_marked_item_use(CachedPagedMenu *menu);
s32 request_familiar_target(CachedPagedMenu *menu);
s32 open_paged_familiar_prompt(CachedPagedMenu *menu);

extern const char *const cached_paged_item_action_labels[];
const char *get_paged_item_action_label(s32 action);


ObjectNodeHeader *open_paged_item_view(CachedPagedMenu *menu);

#endif
