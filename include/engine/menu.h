#ifndef ENGINE_MENU_H
#define ENGINE_MENU_H
struct SpriteFrameState;
struct ObjectPosition;
#include "engine/menu/animated_selection_body.h"
struct DungeonItemEntry;
struct ObjectNodeHeader;
/* Prototypes of the functions defined in src/engine/menu/. */

#include "common.h"
#include "shared/sprite_part_command.h"
#include "engine/menu/selection_menu.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_types.h"
#include "slus/display_commands.h"
#include "engine/menu/animated_panel.h"
#include "engine/menu/backdrop.h"

struct ColorCommand;
struct AnimatedMenuPanelBody;
/* Fields consumed by the menu-line drawer for each registered body. */
typedef struct MenuLinePanel {
    s32 color;
    u16 x;
    s16 y;
    s16 width;
    s16 height;
    s16 blend_mode;
    u16 flags; /* enum MenuLineFlags */
} MenuLinePanel;

/* MenuLinePanel.color sets the tint behind minigame text. */
enum MinigamePanelColor {
    MINIGAME_PANEL_GRAY = 0x00404040, /* Gray of the subtractive panel behind the text of a minigame */
};

enum MenuLineFlags {
    MENU_LINE_SEMI_TRANS = 0x1, /* the tile is blended with what lies behind it */
    MENU_LINE_HIDDEN = 0x2      /* the packets are built but not put into the ordering table */
};

/* Node body of a panel or line drawn by build_menu_line_tile_packets. What stands before the panel belongs to the
 * routine that updates the node. */
typedef struct MenuLineBody {
    s16 state;
    s16 timer;      /* ticks until the panel shows, or until its node goes */
    /* The maker stores context for the update routine it installs. Only that routine reads it by type. For
     * placement or removal it uses a TextGlyphBody owner or TitleMenuBody. Race markers use a runner's
     * ObjectPosition ** for position and size. */
    void *owner;
    MenuLinePanel panel;
    u8 pad_18[0x10]; /* the copied start values are 0x28 bytes long */
} MenuLineBody;

/* Callback payload stored immediately after the animated selection owner node header. */
typedef struct AnimatedSelectionMenuOwnerBody {
    /* 0x00 */ u8 pad_00[4];
    /* 0x04 */ struct ObjectNodeHeader *menu_node;
} AnimatedSelectionMenuOwnerBody;

/* Shared 0x31C-byte body installed on the seven-entry menu backdrop node. */
typedef struct SevenEntryMenuBackdropBody {
    /* 0x00 */ struct ObjectNodeHeader *owner;
    /* 0x04 */ s32 *selection;
    /* 0x008 */ CommandSlot ellipse_glow[BACKDROP_COMMAND_SLOTS]; /* a fan, its colours and a draw mode, as the next two */
    /* 0x080 */ CommandSlot left_glow[BACKDROP_COMMAND_SLOTS];
    /* 0x0F8 */ CommandSlot right_glow[BACKDROP_COMMAND_SLOTS];
    /* 0x170 */ CommandSlot tile_page_commands[BACKDROP_COMMAND_SLOTS];
    /* 0x1E8 */ MenuDisplayBlock template_block;
    /* 0x1F8 */ StorageVector template_vector;
    /* 0x204 */ StorageVector display_position;
    /* 0x210 */ MenuDisplayNode display; /* its next field heads the chain of the seven entries */
    /* 0x220 */ AnimatedPanelLink *node_pointers[7];
    /* 0x23C */ AnimatedPanelLink nodes[7];
    /* 0x2AC */ MenuDisplayBlock blocks[7];
} SevenEntryMenuBackdropBody;

/* SevenEntryMenuBackdropBody.node_pointers indexes the glows and background tiles. */
enum BackdropEntry {
    BACKDROP_ELLIPSE = 0, /* The full ellipse */
    BACKDROP_BOTTOM_RIGHT = 1, /* Draw the shared tile at the bottom right */
    BACKDROP_BOTTOM_LEFT = 2, /* Draw the shared tile at the bottom left */
    BACKDROP_TOP_RIGHT = 3, /* Draw the shared tile at the top right */
    BACKDROP_TOP_LEFT = 4, /* Draw the shared tile at the top left */
    BACKDROP_LEFT_GLOW = 5, /* Show the left corner glow when the selection flag is clear */
    BACKDROP_RIGHT_GLOW = 6, /* Show the mirrored glow on the right when the selection flag is set */
};

/* advance_index_with_directional_clamp.c */
s32 advance_index_with_directional_clamp(s32 index, s32 step, s32 count);

/* animate_selection_menu_entry_spacing.c */
void animate_selection_menu_entry_spacing(AnimatedSelectionMenuBody *obj);

/* animate_selection_menu_index_transition.c */
void animate_selection_menu_index_transition(AnimatedSelectionMenuBody *menu);

/* apply_item_value_modifier.c */
s32 apply_item_value_modifier(s32 base_value, struct DungeonItemEntry *modifier);

/* begin_selection_menu_index_change.c */
void begin_selection_menu_index_change(AnimatedSelectionMenuBody *menu, int index_delta);

/* build_menu_line_tile_packets.c */
s32 build_menu_line_tile_packets(MenuLineBody *first_node, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* call_menu_state_callback.c */
s32 call_menu_state_callback(MenuSelectionBody *obj);

/* create_animated_selection_menu.c */
struct ObjectNodeHeader *create_animated_selection_menu(s32 initial_id);

/* create_animated_selection_menu_owner.c */
struct ObjectNodeHeader *create_animated_selection_menu_owner(struct ObjectNodeHeader *actor, s32 initial_id);

/* create_menu_backdrop.c */
struct ObjectNodeHeader *create_menu_backdrop(struct ObjectNodeHeader *owner, s32 *selection);

/* destroy_animated_selection_menu_owner.c */
void destroy_animated_selection_menu_owner(AnimatedSelectionMenuOwnerBody *menu_owner);

/* find_resolved_selection_menu_index.c */
s32 find_resolved_selection_menu_index(AnimatedSelectionMenuBody *menu, s32 requested_id);

/* flag_object_and_release_inner.c */
void flag_object_and_release_inner(AnimatedMenuPanelNode *obj, s32 unused);

/* handle_animated_selection_menu_cancel.c */
void handle_animated_selection_menu_cancel(AnimatedSelectionMenuOwnerBody *payload);

/* handle_animated_selection_menu_input.c */
void handle_animated_selection_menu_input(AnimatedSelectionMenuBody *menu);

/* handle_selection_menu_input.c */
void handle_selection_menu_input(MenuSelectionBody *obj);

/* init_paired_packet_records.c */
void *init_paired_packet_records(struct ColorCommand *line, const RECT *rect);

/* init_packet_pair_and_gradient.c */
void init_packet_pair_and_gradient(struct OutlinedGradientCommands *commands, const RECT *rect);

/* initialize_menu_backdrop_display_nodes.c */
void initialize_menu_backdrop_display_nodes(SevenEntryMenuBackdropBody *body, s32 node_count);

/* initialize_menu_backdrop_layout.c */
void initialize_menu_backdrop_layout(SevenEntryMenuBackdropBody *backdrop, struct ObjectNodeHeader *owner);

/* layout_menu_backdrop_display_entries.c */
void layout_menu_backdrop_display_entries(SevenEntryMenuBackdropBody *host);

/* assign_menu_object_data_pointers.c */
void assign_menu_object_data_pointers(MenuSelectionWidgets *widgets, StorageVector **group_bases);

/* interpolate_selection_menu_entry_coordinates.c */
void interpolate_selection_menu_entry_coordinates(AnimatedSelectionMenuBody *menu);

/* interpolate_selection_menu_entry_shade.c */
void interpolate_selection_menu_entry_shade(AnimatedSelectionMenuBody *menu);

/* find_panel_style_commands.c */
struct SpritePartTexture *find_panel_style_commands(s32 flags);
s16 read_terminal_tagged_entry_value(struct SpritePartTexture *entries);

/* lookup_item_category_mapped_value.c */
void *lookup_item_category_mapped_value(s32 category_index, s32 record_index);
/* item_effect_descriptor (0x8006E240): the fixed sprite command source of item kind 0x12, used where
 * lookup_item_category_mapped_value would supply a category icon. */
extern SpritePartCommand item_effect_descriptor[];

/* reset_menu_row_positions_and_colors.c */
void reset_menu_row_positions_and_colors(MenuSelectionWidgets *widgets);

/* reset_six_object_leaf_records_second.c */
void initialize_selection_menu_display_rows(MenuSelectionWidgets *widgets, MenuSelectionBody *body, s32 unused_selection);

/* run_state_callback_and_restore.c */
s32 run_state_callback_and_restore(MenuSelectionBody *menu);

/* set_object_cleanup_flag.c */
void set_object_cleanup_flag(struct ObjectNodeHeader *object);

/* init_animated_panel_elements.c */
void init_animated_panel_elements(struct AnimatedMenuPanelBody *obj);

/* update_animated_selection_menu.c */
void update_animated_selection_menu(AnimatedSelectionMenuBody *menu);

/* update_menu_backdrop_variant.c */
void update_menu_backdrop_variant(SevenEntryMenuBackdropBody *backdrop);

/* Data declarations. */
extern u8 menu_element_order[ 4 ];

struct AnimatedMenuPanelBody;
void init_menu_panel_blocks(struct AnimatedMenuPanelBody *panel, s32 x, s32 y, s16 extent);

extern Template96 menu_record_default_template;

#endif
