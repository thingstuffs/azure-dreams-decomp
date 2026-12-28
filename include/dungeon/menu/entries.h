#ifndef DUNGEON_OVL_1831CD8_H
#define DUNGEON_OVL_1831CD8_H
struct ItemMenuPart;
struct ItemViewBody;
#include "common.h"
#include "shared/gpu_packets.h"
#include "slus/display_commands.h"
#include "shared/menu_display.h"
#include "town/shop/storage_menu.h"
#include "shared/timed_stream.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"

typedef struct MenuTextPageState {
    s32 record_type;
    s32 entry_count;
    char *text_page; /* 0x91 bytes, eight 18-byte names */
} MenuTextPageState;

/* Slots of the panel's fifteen-part table. */
enum {
    MENU_PART_PRIMARY_LABEL = 0,
    MENU_PART_RATIO_LABEL = 1,
    MENU_PART_CURSOR = 2, /* the name-list cursor stream writes its handler */
    MENU_PART_GRID_MARKER = 3,
    MENU_PART_GRID_OUTLINE = 4,
    MENU_PART_PROGRESS_BAR = 5,
    MENU_PART_ROWS = 6, /* eight name rows */
    MENU_PART_BOTTOM_ROW = 14,
    MENU_PART_COUNT = 15
};

/* The two line commands are copied with unaligned loads and stores. */
typedef struct {
    ColorCommand command;
} __attribute__((packed)) PackedMenuLine;

/* The page selection uses two lines before the progress bar's command list. */
typedef struct MenuProgressCommands {
    PackedMenuLine lines[2];
    GradientRectCommands bar;
} MenuProgressCommands;

/* A list of the menu panel: which list (kind), its number of entries, and the text built for it (a page of characters
 * or rows of names). */
typedef struct MenuPanelResource {
    s32 kind;
    s32 count;
    char *page_text;
} MenuPanelResource;

/* Panel state shared by the setup, progress update, and countdown routines. */
typedef struct MenuProgressState {
    s32 transition_step;
    s32 transition_steps;
    s32 cell_index;
    s32 repeat_ticks;
    u8 pad10[4];
    s32 page_mode;
    s32 initial_resource_kind;
    u8 pad1C[4];
    s32 enabled;
    u8 pad24[4];
    s32 record_subtype;
    FrameState cursor;
    MenuPanelResource resource;
    ObjectNodeHeader *parent;
    struct ItemViewBody *parent_body;
    MenuProgressCommands *commands;
    StorageDisplayBlock display_block;
    ItemMenuDisplayPosition header_position;
    ItemMenuDisplayPosition display_position;
    ItemMenuDisplayLinks display_binding;
    struct ItemMenuPart *linked_parts;
    struct ItemMenuPart **entries;
} MenuProgressState;
typedef struct ListNode ListNode;

/* The allocated panel adds its buffer list after the shared progress work. */
typedef struct MenuPanelBody {
    MenuProgressState progress;
    void *buffers[7];
} MenuPanelBody;

typedef struct {
    PackedMenuLine lines[2];
} MenuLineTemplate;
char *copy_indexed_menu_string(char *resource, s32 index, s32 unused_data, s32 unused_size);
extern u8 name_entry_preset_names[];
void schedule_item_view_window_callback(ObjectNodeHeader *object);
#include "shared/audio_commands.h"
extern void select_item_view_final_action(ObjectNodeHeader *object);
typedef void (*MenuProgressCallback)(MenuProgressState *progress);
extern MenuProgressCallback menu_enabled_callbacks[2];
extern MenuProgressCallback menu_update_callbacks[2];
extern MenuProgressCallback menu_countdown_callbacks[2];
extern MenuProgressCallback menu_page_countdown_callbacks[2];
union SpriteColor;
struct ColorCommand *func_800499E8(struct ColorCommand *command, const RECT *rect, const union SpriteColor *tint);
extern void *func_8004DC14(const char *text, s32 glyph_style);
extern const char menu_entry_name_prefix[4] __attribute__((aligned(4)));
extern u8 menu_context_chain_indices[16];
extern u8 menu_entry_chain_indices[4];

extern u8 menu_panel_primary_label_commands[];
extern u8 menu_panel_ratio_indicator_commands[];
struct FrameNode; extern struct FrameNode name_list_cursor_template;
#include "engine/util/field_buffer.h"
#include "engine/sprite.h"
#include "dungeon/menu.h"
#include "engine/node/registration.h"
extern int func_8004CAA0(void *object, int unused, void *data);
extern u32 menu_line_light_color;
extern u32 menu_line_dark_color;
extern MenuLineTemplate menu_record_template;
void bind_catalog_detail_parts_turned_away(void);
void restore_catalog_detail_handlers(struct CatalogDisplay *unused_display);
void save_and_hide_catalog_detail_handlers(struct CatalogDisplay *unused_display);
void hide_grid_cursor_and_decoration(struct ItemMenuPart **parts);
void show_grid_cursor_and_decoration(struct ItemMenuPart **parts, ColorCommand *commands);
void position_menu_grid_entries(struct ItemMenuPart **parts, s32 cell_index);
char *allocate_name_entry_character_page(s32 setup_value, s32 setup_data);
s32 count_menu_entry_matches(s32 target_value);
s32 count_menu_entry_pair_matches(s32 target_value, s32 prefix_value);
s32 find_menu_entry_occurrence(s32 target_value, s32 target_occurrence);
s32 find_menu_entry_from_index(s32 target_value, s32 start_index);
s32 find_menu_entry_pair_occurrence(s32 target_value, s32 prefix_value, s32 target_occurrence);
s32 find_menu_entry_by_pair_from_index(s32 match_byte_2, s32 match_byte_1, s32 start_index);
char *pack_selected_menu_entries(s32 held_entry_set, s32 position, s32 entry_count);
char *build_menu_text_page(s32 context, s32 position, s32 entry_count, s32 list_type);
void *reload_name_entry_character_page(MenuPanelResource *resource, s32 resource_arg);
void *reload_name_entry_record_page(MenuPanelResource *resource, s32 resource_arg);
void *refresh_menu_derived_value(MenuTextPageState *resource, s32 replacementInput, s32 calculationInput);
void reload_name_entry_page(s32 *resource, s32 mode, s32 page_start, s32 extra_value);
void reset_menu_countdown_object(MenuProgressState *progress);
void handle_menu_grid_input(MenuProgressState *menu);
void handle_menu_button_input(MenuProgressState *menu);
void invoke_enabled_menu_callback(MenuProgressState *progress);
void update_enabled_menu_callback(MenuProgressState *progress);
void advance_enabled_menu_stream(MenuProgressState *progress);
void draw_menu_progress_bar(MenuProgressState *progress, s32 current, s32 maximum);
void store_scaled_menu_ratio(struct ItemMenuPart **parts, s32 numerator, s32 denominator);
void position_scaled_entries(struct ItemMenuPart **parts, s32 scale_numerator, s32 scale_denominator);
void refresh_menu_entry_resources(struct ItemMenuPart **parts, char *resource_names);
void update_menu_rows_and_progress_bar(MenuProgressState *progress);
void update_menu_progress_bar(MenuProgressState *progress);
void advance_menu_list_opening(MenuProgressState *progress);
void tick_menu_countdown(MenuProgressState *progress);
void advance_menu_page_switch(MenuProgressState *progress);
void advance_menu_opening_rotation(MenuProgressState *progress);
struct ItemMenuPart *link_menu_record_nodes(struct ItemMenuPart **parts);
struct ItemMenuPart *build_menu_entry_chain(struct ItemMenuPart **parts);
void *initialize_menu_record_for_mode(MenuProgressCommands *commands, s32 mode);
void initialize_menu_header_records(MenuProgressState *unused, ItemMenuDisplayLinks *header,
                                    StorageDisplayBlock *block, ItemMenuDisplayPosition *position);
void initialize_menu_panel_rows(MenuProgressState *panel, struct ItemMenuPart **parts);
void start_menu_opening_rotation(MenuProgressState *progress, ObjectNodeHeader *parent, s32 resource_kind);
void initialize_name_list_panel(MenuProgressState *panel, ObjectNodeHeader *parent, s32 initial_resource_kind);
s32 allocate_menu_object_buffers(MenuPanelBody *panel, s32 buffer_param);
void open_menu_list_for_parent_item(struct ObjectNodeHeader *node);
void clear_menu_value_objects(struct ItemMenuPart **parts);
void disable_menu_and_hide_grid_cursor(ObjectNodeHeader *node);
void mark_menu_object_ready(ObjectNodeHeader *node);
ColorCommand *build_menu_draw_packets(ColorCommand *packet, RECT *bounds);
PackedMenuLine *copy_menu_record_template(PackedMenuLine *dest);
#endif
