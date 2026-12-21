#ifndef TOWN_SHOP_STATE_H
#define TOWN_SHOP_STATE_H

struct TownObjectRecord;
struct MovingCollider;
void start_move_toward_view_reference(struct TownObjectRecord *state, struct MovingCollider *collider);

#include "town/shop/object.h"
#include "common.h"


struct PanelRectangleCommands;
/* set_monster_status_panel_height.c */
void set_monster_status_panel_height(struct PanelRectangleCommands *panel, s32 height);

struct DungeonItemEntry;
s32 set_item_menu_state_three(struct DungeonItemEntry *item);
s32 set_item_menu_record_state_five(struct DungeonItemEntry *item);
s32 set_item_menu_flag_and_return_one(u8 *entry_ids, struct DungeonItemEntry *unused_entry);

s32 test_indexed_flag(s32 flag_index);

struct ShopWindow;
/* update_shop_page_edge_flags.c */
void update_shop_page_edge_flags(struct ShopWindow *window);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
s32 count_equipped_entries(struct DungeonItemEntry *entries);
struct StorageMenuObject;
s32 initialize_storage_window_resources(struct StorageMenuObject *menu, s32 input);
void set_indexed_flag(s32 bit_index);
void clear_indexed_flag(s32 bit_index);

#include "shared/item_menu.h"
#include "records/Rec_func_800B683C_arg0.h"
void *link_monster_status_display_entries(ItemMenuPart **parts);
s32 release_monster_status_request_handles(ShopFirstCallbackObject *owner);
void release_item_menu_child_object(ItemMenuObjectNode *object);

/* Address-qualified entries of distinct diagnostic devkit builds. */
s32 test_linked_flag_80700c7c(s32 flag_index);
void set_linked_flag_80700cd0(s32 bit_index);
s32 test_linked_flag_80701134(s32 flag_index);
void set_linked_flag_80700d1c(s32 bit_index);
s32 test_linked_flag_80700dc0(s32 flag_index);

/* Additional diagnostic copies recovered while resolving import floors. */
s32 test_linked_flag_80000c6c(s32 index);

void apply_shop_transaction(void *entries, s32 entry_mode);
void fade_out_shop_window(struct ShopWindow *window);

/* set_indexed_flag at 0x80000B40. */
void func_80000B40(s32 bit_index);

/* test_indexed_flag at 0x80000BE4. */
s32 func_80000BE4(s32 flag_index);

/* clear_indexed_flag at 0x80000B90. */
void func_80000B90(s32 bit_index);

/* Linked copies of clear_indexed_flag. */
void clear_indexed_flag_bit_unless(s32);
void func_80700C28(s32);
void func_80003C1C(s32);

/* Linked copies of set_indexed_flag. */
void set_indexed_flag_bit_unless(s32);
void func_80003BCC(s32);
void func_80700BD8(s32);

/* test_indexed_flag at 0x80003C70. */
s32 test_indexed_flag_treating_indices(s32);

#endif
