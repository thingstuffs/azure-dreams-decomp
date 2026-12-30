#ifndef TOWN_SHOP_H
#define TOWN_SHOP_H
#include "town/shop/home_rank.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
struct ActorRecord;
struct ActorAbility;
struct MovingCollider;

#include "common.h"

#include "town/shop/grid_menu.h"
#include "town/shop/storage_menu.h"
#include "shared/item_menu.h"

void init_item_menu_request_state(ItemMenuObject *object, ObjectNodeHeader *owner);

s32 count_town_items(void);
void arrange_ten_objects_in_columns(ItemMenuPart **objects);
void fill_ten_paged_output_slots(ItemMenuPart **part_table, StoragePage *page_info, DungeonItemEntry **record_table);

struct ItemMenuPart;
struct ItemMenuObject;
struct ShopWindow;
struct ShopWindowWidgets;

/* Shop, inventory, storage and monster status menu operations. */
s32 is_in_monster_hut_map(void);

struct ObjectNodeHeader;
struct ObjectNodeHeader *create_item_menu_object(struct ObjectNodeHeader **list_head);

s32 count_free_item_slots(void);

#include "shared/entity.h"
void update_five_step_fixed_point_ramp(ItemMenuObject *menu);
void *format_ability_level_text(s32 ability_level, u8 *outputBuffer);
void collect_selected_record_values(DungeonItemEntry **output, ActorRecord *actor);
void close_twin_shop(ObjectNodeHeader *shop);
s32 count_town_items_at_fixed_table(void);
void ease_rgb_to_neutral_gray(StorageMenuObject *object);
void fill_actor_ability_and_item_slots(ActorRecord *actor, ItemMenuPart **output);
s32 get_monster_hut_size_index(void);
DungeonItemEntry *find_unused_pool_slot(DungeonItemEntry **used_addrs, s32 pool_index, s32 slot_count);
DungeonItemEntry *find_unused_default_pool_slot(void);
s32 find_free_entry_index(const DungeonItemEntry *item, s32 entry_count);
s32 get_storage_capacity_by_home_rank(void);
void handle_grid_menu_input(GridMenuObject *menu);
void handle_twin_shop_input(GridMenuObject *menu);
void refresh_selected_item_name_with_fallback(GridMenuObject *grid);
void populate_display_row(DungeonItemEntry *item, ItemMenuPart **parts, s32 row);
void populate_spell_display_row(struct ActorAbility *ability, ItemMenuPart **parts, s32 row_index);
void fade_shop_change_indicators(struct ShopWindow *window);
s32 select_choice_from_input_flags(StorageMenuObject *menu);
void set_shop_slot_colors(struct ShopWindow *window, s32 index);
void set_shop_page_and_selection(struct ObjectNodeHeader *node, s32 page, s32 selected_entry);
void set_status_from_flagged_total(GridMenuObject *grid);
void set_shop_selected_entry(struct ObjectNodeHeader *node, s32 selected_entry);

struct ItemMenuTransition;
void animate_item_menu_cursor_transition(struct ItemMenuTransition *transition);
s32 check_shop_entry_type_and_flags(DungeonItemEntry *item);
s32 count_nonzero_entries(DungeonItemEntry **entries);
struct ItemMenuInput;
void release_item_menu_display(struct ItemMenuInput *menu_input);
void reset_five_shop_slots(struct ShopWindow *owner);
void update_current_shop_page(struct ShopWindow *list);

struct FloatingNumberWidgetBody;
void ease_value_and_remove_node(struct FloatingNumberWidgetBody *widget);
void init_alternate_storage_cursors(AlternateStorageOwner *record);

struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;
void move_item_to_player_and_try_pickup(struct TownObjectRecord *actor, struct MovingCollider *collider,
                                        struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void collide_until_timeout_then_retarget(struct TownObjectRecord *object, struct MovingCollider *collider,
                                         struct ObjectPosition *position, s32 sprite);

void update_item_menu_object_animation(struct ItemMenuTransition *transition);
u8 *clear_bytes(void *data, s32 length);
void add_item_and_store_familiar_snapshot(s32 entry_index, const struct DungeonItemEntry *item);
void format_and_display_entity_stats(struct ActorRecord *actor, ItemMenuPart **panels);
void init_storage_cursor(struct StorageOwner *storage);
void init_storage_display_links(struct ItemMenuDisplayLinks *links, union MenuDisplayBlock *display,
                                ItemMenuDisplayPosition *position);
ItemMenuPart *link_shop_nodes_in_configured_order(struct ShopWindowWidgets *node_table);
void populate_display_rows(struct ActorRecord *actor, ItemMenuPart **display);
s32 set_hut_slot_target(s32 entryIndex);
void set_menu_part_text_at(ItemMenuPart *part, char *text, s32 style, s16 x, s32 y);
struct ItemMenuInputObject;
void set_item_move_source_and_destination(struct ItemMenuInputObject *menu, s32 index);
void update_storage_display(struct StorageOwner *storage);
void position_alternate_storage_cursors_of_node(ObjectNodeHeader *node);
void position_storage_menu_cursors(ObjectNodeHeader *node);

struct ShopMenu;
struct ItemMenuInputObject;
void close_item_move_menu(struct ItemMenuInputObject *menu);
void init_shop_window(struct ShopWindow *window, ObjectNodeHeader *owner, s32 selected_entry, s32 entry_count, s32 page,
                      s32 last_page, DungeonItemEntry *items, s32 price_mode);
s32 get_item_list_capacity(s32 mode);
void close_shop(struct ShopMenu *shop);
void fade_menu_side_indicators(struct ItemMenuObject *menu);

void clamp_selection_and_refresh_menus(struct ItemMenuInputObject *menu);
s32 move_item_to_list(struct ItemMenuInputObject *menu);
void apply_input_choice_value(StorageMenuObject *menu);
void set_storage_choice_color(StorageMenuObject *menu, s32 entry_index);
void fade_choice_slot_colors(StorageMenuObject *menu);
void update_active_entry_and_notify_handlers(struct ItemMenuInputObject *menu, s32 cursor_step);

char *format_compared_stat_pairs(char *text, ActorRecord *actor);

DungeonItemEntry *build_shop_goods_entries(DungeonItemEntry *entries);

struct ObjectNodeHeader;
extern struct ObjectNodeHeader *shop_scene_registration_handle;

extern DungeonItemEntry shop_scene_goods_entries[];

struct ObjectNodeHeader *open_shop_with_goods_entries(void);

extern char player_name_title_separator[];
extern const char *shop_confirm_limit_reject_script;
extern const char *shop_confirm_locked_item_script;
extern void *shop_selected_slot_handlers[];
extern unsigned char storage_item_chain_indices[16];
extern u8 storage_owner_chain_indices[];

extern u8 town_money_display_gold_suffix_message[];
extern char town_monster_tamer_title_label_message[];
extern DungeonItemEntry *item_pool_base_pointers[];

s32 has_room_for_shop_item(GridMenuObject *grid);
void fill_storage_page_slots(StorageOwner *storage);
void show_player_name_title_and_status(struct ActorRecord *actor, ItemMenuPart **parts);
void update_storage_page_indicators(StorageOwner *control);
void forward_record_fields_to_page_loader(ItemMenuPart **outputs, StorageOwner *storage);

char *format_gauge_text(char *text, ActorRecord *actor);

void spawn_queued_item_object(struct ObjectPosition *position);

void remove_monster_status_object(struct ObjectNodeHeader *object);

void release_storage_item_menu(struct ObjectNodeHeader *object);

ObjectNodeHeader *create_item_menu_display_controller(ObjectNodeHeader *owner, s32 item_index, s32 x, s32 y,
                                                      DungeonItemEntry *item);

struct ShopFirstCallbackObject;
s32 queue_monster_status_reload(struct ShopFirstCallbackObject *);

void draw_formatted_monster_status_text(ActorRecord *actor, ItemMenuPart **display);
s32 normalize_monster_status_species_code(s32 species);

void del_t_item_w_ptr(DungeonItemEntry *item_ptr);

#include "shared/game_state.h"
void itm_mon_koyaw_set(s32 slot, DungeonItemEntry *entry, TownSlotSnapshot *snapshot, s8 taken_from_hut);
s32 find_first_vacant_record(const TownSlotSnapshot *records, s32 count);

/* collect_selected_record_values writes into an equipment pointer array supplied by each caller. */
#define STATUS_EQUIPMENT_CAPACITY 3 /* Allow a weapon, a shield and the player’s additional display item */

#endif
