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
    s32 target_value;
    s32 entry_count;
    s32 text_page;
} MenuTextPageState;

/* The resource name combines a shared prefix and a row-specific suffix. */
typedef struct MenuRowName {
    s32 prefix;
    char suffix[0x1C];
} MenuRowName;
/* Slots of the panel's fifteen-part table. */
enum {
    MENU_PART_PRIMARY_LABEL = 0,
    MENU_PART_RATIO_LABEL = 1,
    MENU_PART_CURSOR = 2, /* the name-list cursor stream writes its handler */
    MENU_PART_AUXILIARY_LABEL = 3,
    MENU_PART_TOP_ROW = 4,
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

/* The selected resource and the packed names returned by its loader. */
typedef struct MenuPanelResource {
    s32 kind;
    s32 count;
    char *names;
} MenuPanelResource;

/* Panel state shared by the setup, progress update, and countdown routines. */
typedef struct MenuProgressState {
    s32 current;
    s32 maximum;
    s32 cell_index;
    s32 repeat_ticks;
    u8 pad10[4];
    s32 mode;
    s32 initial_resource_kind;
    u8 pad1C[4];
    s32 enabled;
    u8 pad24[4];
    s32 resource_argument;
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
    u16 *buffers[7];
} MenuPanelBody;

typedef struct {
    PackedMenuLine lines[2];
} MenuLineTemplate;
char *copy_indexed_menu_string(char *resource, s32 index, s32 unused_data, s32 unused_size);
extern void strncpy();
extern u8 name_entry_preset_names[];
char * func_80069E88();
void reset_object_to_default_data(ObjectNodeHeader *object);
#include "shared/audio_commands.h"
extern void set_item_state_from_object(ObjectNodeHeader *object);
typedef void (*MenuProgressCallback)(MenuProgressState *progress);
extern MenuProgressCallback menu_enabled_callbacks[2];
extern MenuProgressCallback menu_update_callbacks[2];
extern MenuProgressCallback menu_countdown_callbacks[2];
extern MenuProgressCallback menu_page_countdown_callbacks[2];
union SpriteColor;
struct ColorCommand *func_800499E8(struct ColorCommand *command, const RECT *rect, const union SpriteColor *tint);
extern RECT menu_progress_bar_rect[2];
extern char *strncat(void *, void *, s32);
extern void *func_8004DC14(const char *text, s32 glyph_style);
extern s32 menu_entry_name_prefix;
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
void initialize_linked_value_records(void);
void restore_linked_values_from_backup(struct CatalogDisplay *unused_display);
void backup_and_clear_linked_values(struct CatalogDisplay *unused_display);
void clear_menu_state_values(struct ItemMenuPart **parts);
void set_entry_destination_and_value(struct ItemMenuPart **parts, ColorCommand *commands);
void position_menu_grid_entries(struct ItemMenuPart **parts, s32 cell_index);
char *configure_menu_resource(s32 setup_value, s32 setup_data);
s32 count_menu_entry_matches(s32 target_value);
s32 count_menu_entry_pair_matches(s32 target_value, s32 prefix_value);
s32 find_menu_entry_occurrence(s32 target_value, s32 target_occurrence);
s32 find_menu_entry_from_index(s32 target_value, s32 start_index);
s32 find_menu_entry_pair_occurrence(s32 target_value, s32 prefix_value, s32 target_occurrence);
s32 find_menu_entry_by_pair_from_index(s32 match_byte_2, s32 match_byte_1, s32 start_index);
char *pack_selected_menu_entries(s32 held_entry_set, s32 position, s32 entry_count);
s32 build_menu_text_page(s32 context, s32 scroll_y, s32 entry_count, s32 list_type);
void *refresh_menu_record_resource(MenuPanelResource *resource, s32 resource_arg);
void *rebuild_menu_resource(MenuPanelResource *resource, s32 resource_arg);
void *refresh_menu_derived_value(MenuTextPageState *resource, s32 replacementInput, s32 calculationInput);
void dispatch_menu_state_update(s32 *resource, s32 mode, s32 page_start, s32 extra_value);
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
void update_menu_object_data(MenuProgressState *progress);
void update_menu_progress_bar(MenuProgressState *progress);
void dispatch_menu_update_callback(MenuProgressState *progress);
void tick_menu_countdown(MenuProgressState *progress);
void run_menu_countdown_callback(MenuProgressState *progress);
void advance_menu_value_fade(MenuProgressState *progress);
struct ItemMenuPart *link_menu_record_nodes(struct ItemMenuPart **parts);
struct ItemMenuPart *build_menu_entry_chain(struct ItemMenuPart **parts);
void *initialize_menu_record_for_mode(MenuProgressCommands *commands, s32 mode);
void initialize_menu_header_records(MenuProgressState *unused, ItemMenuDisplayLinks *header,
                                    StorageDisplayBlock *block, ItemMenuDisplayPosition *position);
void initialize_menu_panel_rows(MenuProgressState *panel, struct ItemMenuPart **parts);
void initialize_menu_record_range(MenuProgressState *progress, ObjectNodeHeader *parent, s32 resource_kind);
void initialize_menu_object_from_data(MenuProgressState *panel, ObjectNodeHeader *parent, s32 initial_resource_kind);
s32 allocate_menu_object_buffers(MenuPanelBody *panel, s32 buffer_param);
void install_menu_object_handler(struct ObjectNodeHeader *node);
void clear_menu_value_objects(struct ItemMenuPart **parts);
void clear_menu_embedded_state(ObjectNodeHeader *node);
void mark_menu_object_ready(ObjectNodeHeader *node);
ColorCommand *build_menu_draw_packets(ColorCommand *packet, RECT *bounds);
PackedMenuLine *copy_menu_record_template(PackedMenuLine *dest);
#endif
