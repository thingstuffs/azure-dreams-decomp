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



void initialize_item_menu_request_state(ItemMenuObject *object, ItemMenuStateNode *owner);

s32 count_town_items(void);
void arrange_ten_objects_in_columns(ItemMenuPart **objects);
void fill_ten_paged_output_slots(ItemMenuPart **part_table, StoragePage *page_info, DungeonItemEntry **record_table);

struct ItemMenuPart;
struct ItemMenuObject;
struct ShopWindow;
struct ShopWindowWidgets;



typedef struct ShopRecordResetObject {
    void *owner_body;
    u8 pad_04[4];
    s32 ramp_step;
    u8 pad_0C[0xC];
    ObjectNodeHeader *owner_node;
    FrameState stream_state;
    u8 pad_28[0x74];
    ItemMenuDisplayBlock *step_resources;
    u8 pad_A0[8];
    ItemMenuPart **record_resources;
} ShopRecordResetObject;

/* Functions and data declared for other files. */
s32 is_map_state_in_special_range(void);

struct ObjectNodeHeader;
struct ObjectNodeHeader *create_item_menu_object(struct ObjectNodeHeader **list_head);

s32 advance_shop_entry_index_107(s32 index);
s32 count_free_item_slots(void);

#include "shared/entity.h"
void advance_five_step_fixed_point_ramp(ShopRecordResetObject *menu);
void *build_encoded_display_sequence(s32 source, u8 *outputBuffer);
void collect_selected_record_values(DungeonItemEntry **output, ActorRecord *actor);
void close_twin_shop(ObjectNodeHeader *shop);
s32 count_town_items_at_fixed_table(void);
void ease_rgb_to_neutral_gray(StorageMenuObject *object);
void fill_display_slots(ActorRecord *actor, ItemMenuPart **output);
s32 find_target_index_in_list(void);
DungeonItemEntry *find_unused_pool_slot(DungeonItemEntry **used_addrs, s32 pool_index, s32 slot_count);
DungeonItemEntry *find_unused_default_pool_slot(void);
s32 find_free_entry_index(const DungeonItemEntry *item, s32 entry_count);
s32 get_mode_selected_value(void);
void handle_grid_menu_input(GridMenuObject *menu);
void handle_twin_shop_input(GridMenuObject *menu);
void refresh_selected_item_name_with_fallback(GridMenuObject *entry_table);
void populate_display_row(DungeonItemEntry *item, ItemMenuPart **parts, s32 row);
void populate_action_display_row(struct ActorAbility *ability, ItemMenuPart **parts, s32 row_index);
void fade_shop_change_indicators(struct ShopWindow *window);
s32 select_choice_from_input_flags(StorageMenuObject *menu);
void set_shop_slot_colors(struct ShopWindow *window, s32 index);
void set_shop_page_and_selection(struct ObjectNodeHeader *node, s32 value_10, s32 value_08);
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
void apply_linked_record_defaults(AlternateStorageOwner *record);

struct MotionVector;
struct ObjectPosition;
struct TownActor;
struct TownObjectRecord;
struct SpriteFrameState;
void move_toward_view_reference(struct TownObjectRecord *actor, struct TownObjectRecord *context, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void update_entity_until_countdown_ends(struct TownObjectRecord *object, struct MovingCollider *update_ctx, struct ObjectPosition *position, s32 finish_ctx);

void advance_item_menu_object_animation(struct ItemMenuTransition *transition);
u8 *clear_bytes(void *data, s32 length);
void install_slot_record_with_extra_data(s32 entry_index, const struct DungeonItemEntry *item);
void format_and_display_entity_stats(struct ActorRecord *actor, ItemMenuPart **panels);
void initialize_storage_cursor(struct StorageOwner *storage);
void initialize_storage_display_links(struct ItemMenuDisplayLinks *links, union StorageDisplayBlock *primary, ItemMenuDisplayPosition *secondary);
ItemMenuPart *link_shop_nodes_in_configured_order(struct ShopWindowWidgets *node_table);
void populate_display_rows(struct ActorRecord *actor, ItemMenuPart **display);
s32 set_shop_target_to_entry(s32 entryIndex);
void set_storage_entry_text(ItemMenuPart *part, char *text, s32 style, s16 x, s32 y);
struct ItemMenuInputObject;
void store_shop_display_preset(struct ItemMenuInputObject *menu, s32 index);
void update_storage_display(struct StorageOwner *storage);
void position_decimal_digits_node(ObjectNodeHeader *node);
void set_alternate_menu_node_coordinates(ObjectNodeHeader *node);

struct ShopMenu;
struct ItemMenuInputObject;
void close_item_move_menu(struct ItemMenuInputObject *menu);
void setup_shop_window(struct ShopWindow *window, ObjectNodeHeader *owner, s32 setup_value_2, s32 setup_value_3, s32 setup_value_4, s32 setup_value_5, DungeonItemEntry *items, s32 setup_value_7);
s32 get_mode_value_or_default(s32 mode);
void close_shop(struct ShopMenu *shop);
void fade_menu_side_indicators(struct ShopRecordResetObject *menu);

void decrement_entry_and_notify_handlers(struct ItemMenuInputObject *menu);
s32 move_item_to_list(struct ItemMenuInputObject *menu);
void apply_input_choice_value(StorageMenuObject *menu);
void write_choice_template_value(StorageMenuObject *menu, s32 entry_index);
void fade_choice_slot_colors(StorageMenuObject *menu);
void update_active_entry_and_notify_handlers(struct ItemMenuInputObject *menu, s32 cursor_step);

void *format_compared_stat_pairs(void *text, ActorRecord *actor);

DungeonItemEntry *build_shop_goods_entries(DungeonItemEntry *entries);

struct ObjectNodeHeader;
extern struct ObjectNodeHeader *shop_scene_registration_handle;

extern DungeonItemEntry shop_scene_entry_bytes[];

struct ObjectNodeHeader *open_shop_with_goods_entries(void);

extern u16 shop_entry_107_guard_flag[];
extern u16 shop_entry_278_guard_flag[];
extern u8 town_monster_capacity_building_ids[];
extern s8 home_rank_storage_capacities[];
extern char player_name_title_separator[];
extern const char *shop_confirm_limit_reject_script;
extern const char *shop_confirm_locked_item_script;
extern void *shop_selected_slot_end_colors[];
extern unsigned char storage_item_chain_indices[16];
extern u8 storage_owner_chain_indices[];

extern u8 town_money_display_gold_suffix_message[];
extern char town_monster_tamer_title_label_message[];
extern DungeonItemEntry *item_pool_base_pointers[];

s32 check_entry_limit_or_combined_value(GridMenuObject *grid);
void forward_source_data_to_component(StorageOwner *storage);
void build_display_entry_string(struct ActorRecord *actor, ItemMenuPart **parts);
void update_storage_page_indicators(StorageOwner *control);
void forward_record_fields_to_page_loader(ItemMenuPart **outputs, StorageOwner *storage);

/* Functions defined in this file. */
void *format_gauge_text(void *output, void *stats);

void spawn_queued_item_object(struct ObjectPosition *position);

void destroy_monster_status_object(struct ObjectNodeHeader *object);

void release_storage_item_menu(struct ObjectNodeHeader *object);


ObjectNodeHeader *create_item_menu_display_controller(ItemMenuStateNode *owner, s32 position, s32 x, s32 y, DungeonItemEntry *item);


struct ShopFirstCallbackObject;
s32 queue_monster_status_reload(struct ShopFirstCallbackObject *);

void draw_formatted_monster_status_text(ActorRecord *actor, ItemMenuPart **display);
s32 normalize_monster_status_species_code(s32 species);

void del_t_item_w_ptr(DungeonItemEntry *item_ptr);

#include "shared/game_state.h"
void itm_mon_koyaw_set(s32 slot, DungeonItemEntry *entry, TownSlotSnapshot *snapshot, s8 record_byte);
s32 find_first_vacant_record(const TownSlotSnapshot *records, s32 count);

#endif
