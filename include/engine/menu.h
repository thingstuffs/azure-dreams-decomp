#ifndef ENGINE_MENU_H
#define ENGINE_MENU_H
#include "engine/menu/animated_selection_body.h"
struct DungeonItemEntry;
struct ObjectNodeHeader;
/* Prototypes of the functions defined in src/engine/menu/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "engine/menu/selection_menu.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_types.h"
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
    u16 flags;
} MenuLinePanel;

/* The drawer skips the updater work at the front of the body. */
typedef struct MenuLineBody {
    u8 pad_00[8];
    MenuLinePanel panel;
} MenuLineBody;

/* Callback payload stored immediately after the animated selection owner node header. */
typedef struct AnimatedSelectionMenuOwnerBody {
    /* 0x00 */ u8 pad_00[4];
    /* 0x04 */ struct ObjectNodeHeader *result;
} AnimatedSelectionMenuOwnerBody;

/* Shared 0x31C-byte body installed on the seven-entry menu backdrop node. */
typedef struct SevenEntryMenuBackdropBody {
    /* 0x00 */ struct ObjectNodeHeader *owner;
    /* 0x04 */ s32 *selection;
    /* 0x008 */ u8 ellipse_commands[0x78];
    /* 0x080 */ u8 upper_commands[0x78];
    /* 0x0F8 */ u8 lower_commands[0x78];
    /* 0x170 */ Prim12 tile_page_commands[4];
    /* 0x1A0 */ u8 pad_1A0[0x48];
    /* 0x1E8 */ MenuDisplayBlock template_block;
    /* 0x1F8 */ DisplayPositionWords template_vector;
    /* 0x204 */ DisplayPositionWords display_position;
    /* 0x210 */ u8 template_anchor[0x0C];
    /* 0x21C */ void *display_node_chain;
    /* 0x220 */ AnimatedPanelLink *node_pointers[7];
    /* 0x23C */ AnimatedPanelLink nodes[7];
    /* 0x2AC */ MenuDisplayBlock blocks[7];
} SevenEntryMenuBackdropBody;

/* advance_index_with_directional_clamp.c */
s32 advance_index_with_directional_clamp(s32 index, s32 step, s32 count);

/* animate_selection_menu_entry_spacing.c */
void animate_selection_menu_entry_spacing(AnimatedSelectionMenuBody *obj);

/* animate_selection_menu_index_transition.c */
void animate_selection_menu_index_transition(AnimatedSelectionMenuBody *state);

/* apply_item_value_modifier.c */
s32 apply_item_value_modifier(s32 base_value, struct DungeonItemEntry *modifier);

/* begin_selection_menu_index_change.c */
void begin_selection_menu_index_change(AnimatedSelectionMenuBody *object, int target);

/* build_menu_line_tile_packets.c */
s32 build_menu_line_tile_packets(MenuLineBody *first_node);

/* call_menu_state_callback.c */
s32 call_menu_state_callback(MenuSelectionBody *obj);

/* create_animated_selection_menu.c */
struct ObjectNodeHeader *create_animated_selection_menu(s32 initial_id);

/* create_animated_selection_menu_owner.c */
struct ObjectNodeHeader *create_animated_selection_menu_owner(struct ObjectNodeHeader *actor, s32 initial_id);
/* Registered code-address alias of create_animated_selection_menu_owner. */
struct ObjectNodeHeader *D_8004F5F4(struct ObjectNodeHeader *actor, s32 initial_id);

/* create_menu_backdrop.c */
struct ObjectNodeHeader *create_menu_backdrop(struct ObjectNodeHeader *owner, s32 *selection);

/* destroy_animated_selection_menu_owner.c */
void destroy_animated_selection_menu_owner(AnimatedSelectionMenuOwnerBody *object);

/* find_resolved_selection_menu_index.c */
s32 find_resolved_selection_menu_index(AnimatedSelectionMenuBody *menu, s32 requested_id);

/* flag_object_and_release_inner.c */
void flag_object_and_release_inner(AnimatedMenuPanelNode *obj, s32 unused);

/* handle_animated_selection_menu_cancel.c */
void handle_animated_selection_menu_cancel(AnimatedSelectionMenuOwnerBody *payload);

/* handle_animated_selection_menu_input.c */
void handle_animated_selection_menu_input(AnimatedSelectionMenuBody *menu);

/* handle_selection_menu_input.c */
void handle_selection_menu_input(MenuSelectionBody *object);

/* init_paired_packet_records.c */
void *init_paired_packet_records(struct ColorCommand *line, const RECT *rect);

/* init_packet_pair_and_gradient.c */
void init_packet_pair_and_gradient(u8 *packets, const RECT *rect);

/* initialize_menu_backdrop_display_nodes.c */
void initialize_menu_backdrop_display_nodes(SevenEntryMenuBackdropBody *body, s32 node_count);

/* initialize_menu_backdrop_layout.c */
void initialize_menu_backdrop_layout(SevenEntryMenuBackdropBody *object, struct ObjectNodeHeader *owner);

/* layout_menu_backdrop_display_entries.c */
void layout_menu_backdrop_display_entries(SevenEntryMenuBackdropBody *body);

/* allocate_selection_menu_entry_buffers.c */
void assign_menu_object_data_pointers(MenuSelectionWidgets *widgets, DisplayPositionWords **group_bases);

/* interpolate_selection_menu_entry_coordinates.c */
void interpolate_selection_menu_entry_coordinates(AnimatedSelectionMenuBody *state);

/* interpolate_selection_menu_entry_shade.c */
void interpolate_selection_menu_entry_shade(AnimatedSelectionMenuBody *state);

/* lookup_menu_value_for_flags.c */
struct SpritePartTexture *lookup_menu_value_for_flags(s32 flags);
s16 read_terminal_tagged_entry_value(struct SpritePartTexture *entries);

/* lookup_item_category_mapped_value.c */
void *lookup_item_category_mapped_value(s32 category_index, s32 record_index);
/* item_effect_descriptor (0x8006E240): the fixed sprite command source of item kind 0x12, used where
 * lookup_item_category_mapped_value would supply a category icon. */
extern u8 item_effect_descriptor[];

/* reset_menu_slot_leaf_records.c */
void reset_menu_slot_leaf_records(MenuSelectionWidgets *widgets);

/* reset_six_object_leaf_records_second.c */
void initialize_gauge_menu_display_rows(MenuSelectionWidgets *widgets, MenuSelectionBody *body, s32 unused_selection);

/* run_state_callback_and_restore.c */
s32 run_state_callback_and_restore(MenuSelectionBody *state);

/* set_object_cleanup_flag.c */
void set_object_cleanup_flag(struct ObjectNodeHeader *object);

/* init_animated_panel_elements.c */
void init_animated_panel_elements(struct AnimatedMenuPanelBody *obj);

/* update_animated_selection_menu.c */
void update_animated_selection_menu(AnimatedSelectionMenuBody *object);

/* update_menu_backdrop_variant.c */
void update_menu_backdrop_variant(SevenEntryMenuBackdropBody *object);

/* Data declarations. */
extern u8 menu_element_order[ 4 ];

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct AnimatedMenuPanelBody;
void init_menu_panel_blocks(struct AnimatedMenuPanelBody *object, s32 x, s32 y, s16 extent);

extern Template96 menu_record_default_template;

#endif
