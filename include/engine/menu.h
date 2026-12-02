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

struct ObjA464;
struct ColorCommand;
struct AnimatedMenuPanelBody;
struct S_800506BC_Ctx;
struct S_800506BC_Obj;
struct S_80053A88_Node;

/* Callback payload stored immediately after the animated selection owner node header. */
typedef struct AnimatedSelectionMenuOwnerBody {
    /* 0x00 */ u8 pad_00[4];
    /* 0x04 */ void *result;
} AnimatedSelectionMenuOwnerBody;

typedef struct SevenEntryMenuBackdropDisplayBlock {
    s32 words[4];
} SevenEntryMenuBackdropDisplayBlock;

typedef struct SevenEntryMenuBackdropNode {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ SevenEntryMenuBackdropDisplayBlock *display_block;
    /* 0x08 */ DisplayPositionWords *position;
    /* 0x0C */ s32 unk_0C;
} SevenEntryMenuBackdropNode;

typedef struct SevenEntryMenuBackdropCoordinates {
    u8 pad_00[8];
    /* 0x08 */ s16 x;
    /* 0x0A */ s16 y;
} SevenEntryMenuBackdropCoordinates;

typedef struct SevenEntryMenuBackdropEntry {
    /* 0x00 */ void *buffer;
    /* 0x04 */ SevenEntryMenuBackdropCoordinates *coordinates;
} SevenEntryMenuBackdropEntry;

typedef struct SevenEntryMenuBackdropState {
    s32 value;
} SevenEntryMenuBackdropState;

/* Shared 0x31C-byte body installed on the seven-entry menu backdrop node. */
typedef struct SevenEntryMenuBackdropBody {
    /* 0x00 */ struct ObjectNodeHeader *owner;
    /* 0x04 */ union { s32 value; SevenEntryMenuBackdropState *state; } state;
    /* 0x08 */ u8 pad_08[0x1E0];
    /* 0x1E8 */ MenuDisplayBlock template_block;
    /* 0x1F8 */ DisplayPositionWords template_vector;
    /* 0x204 */ DisplayPositionWords display_position;
    /* 0x210 */ u8 template_anchor[0x0C];
    /* 0x21C */ void *display_node_chain;
    union {
        struct {
            /* 0x220 */ SevenEntryMenuBackdropNode *node_pointers[7];
            /* 0x23C */ SevenEntryMenuBackdropNode nodes[7];
            /* 0x2AC */ SevenEntryMenuBackdropDisplayBlock blocks[7];
        } initializer;
        struct {
            /* 0x220 */ SevenEntryMenuBackdropEntry *entries[7];
            u8 pad_23C[0xE0];
        } layout;
        struct {
            u8 pad_220[0x6C];
            /* 0x28C */ void *upper_buffer;
            u8 pad_290[0x0C];
            /* 0x29C */ void *lower_buffer;
            u8 pad_2A0[0x7C];
        } variant;
    } view;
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
s32 build_menu_line_tile_packets(struct S_80053A88_Node *first_node);

/* call_menu_state_callback.c */
s32 call_menu_state_callback(MenuSelectionBody *obj);

/* create_animated_selection_menu.c */
void *create_animated_selection_menu(void *init_data);

/* create_animated_selection_menu_owner.c */
void *create_animated_selection_menu_owner(void *unused, void *source);
/* Registered code-address alias of create_animated_selection_menu_owner. */
void *D_8004F5F4(void *unused, void *source);

/* create_menu_backdrop.c */
void *create_menu_backdrop(struct ObjectNodeHeader *owner, s32 state);

/* destroy_animated_selection_menu_owner.c */
void destroy_animated_selection_menu_owner(AnimatedSelectionMenuOwnerBody *object);

/* find_resolved_selection_menu_index.c */
s32 find_resolved_selection_menu_index(AnimatedSelectionMenuBody *menu, void *object);

/* flag_object_and_release_inner.c */
void flag_object_and_release_inner(struct ObjA464 *obj, s32 unused);

/* handle_animated_selection_menu_cancel.c */
void handle_animated_selection_menu_cancel(AnimatedSelectionMenuOwnerBody *payload);

/* handle_animated_selection_menu_input.c */
void handle_animated_selection_menu_input(AnimatedSelectionMenuBody *menu);

/* handle_selection_menu_input.c */
void handle_selection_menu_input(void *object);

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
void assign_menu_object_data_pointers(s32 *objects, s32 *group_bases);

/* interpolate_selection_menu_entry_coordinates.c */
void interpolate_selection_menu_entry_coordinates(AnimatedSelectionMenuBody *state);

/* interpolate_selection_menu_entry_shade.c */
void interpolate_selection_menu_entry_shade(AnimatedSelectionMenuBody *state);

/* lookup_menu_value_for_flags.c */
s32 lookup_menu_value_for_flags(s32 flags);

/* lookup_item_category_mapped_value.c */
s32 lookup_item_category_mapped_value(s32 category_index, s32 record_index);

/* reset_menu_slot_leaf_records.c */
void reset_menu_slot_leaf_records(void *slots);

/* reset_six_object_leaf_records_second.c */
void initialize_gauge_menu_display_rows(struct S_800506BC_Obj *obj, struct S_800506BC_Ctx *ctx, void *unused_data);

/* run_state_callback_and_restore.c */
s32 run_state_callback_and_restore(MenuSelectionBody *state);

/* set_object_cleanup_flag.c */
void set_object_cleanup_flag(unsigned short *object_fields);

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
