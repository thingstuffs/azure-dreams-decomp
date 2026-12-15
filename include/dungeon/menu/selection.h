#ifndef DUNGEON_OVL_1831370_H
#define DUNGEON_OVL_1831370_H
struct ItemMenuPart;
#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"
#include "m2c_compat.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "slus/display_commands.h"

/* The selection editor embeds its display head and owns a separate four-part pool. */
typedef struct TextEditorChild {
    s32 open_step;
    s32 repeat_ticks;
    s32 selection;
    s32 item_category;
    s32 list_index;
    char *text;
    u8 pad_18[4];
    ObjectNodeHeader *parent;
    ColorCommand variant_marker;
    ColorCommand selection_marker;
    MenuDisplayBlock block;
    DisplayPositionWords vector;
    ItemMenuDisplayPosition part_vector;
    MenuDisplayNode display;
    struct ItemMenuPart **parts;
    void *part_pool; /* the parts' pool handle: func_80048EE4 stores it, flag_object_for_removal releases it */
} TextEditorChild;
typedef struct S_800491F4 S_800491F4;
#include "slus.h"
extern u8 text_editor_pair_limits[9];
void *func_8004DC14(char *text, s32 glyph_style);
extern s16 SD_Call(s32);
void *memset(void *dest, s32 value, s32 size);
#include "engine/text.h"
char *strcpy(char *destination, const char *source);
extern s32 text_editor_packet_payload;
extern u8 menu_selection_chain_indices[5];

extern void *text_editor_window_record_lists[2];
extern s32 func_80048EE4(void *pool, s32 record_count);
extern void set_menu_part_vectors(struct ItemMenuPart **entries, ItemMenuDisplayPosition *value, s32 count);
#include "engine/graphics.h"
#include "dungeon/menu.h"
extern int D_800814A0;
extern u8 text_editor_empty_pair[12];
void position_text_editor_cursor(struct ItemMenuPart **parts, s32 index);
s32 wrap_text_editor_selection(s32 input_value, s32 target, s32 lookup_index);
void rebuild_label_glyphs(struct ItemMenuPart **parts, char *text);
void update_menu_selection_from_input(TextEditorChild *menu);
void move_text_editor_selection_back(ObjectNodeHeader *node);
void clear_object_buffer_and_state(ObjectNodeHeader *objectAddress);
void step_menu_open_animation(TextEditorChild *step);
ColorCommand *initialize_variant_packet(ColorCommand *packet, s32 variant);
void set_descriptor_fields_and_flag(ColorCommand *packet);
S_800491F4 *build_menu_selection_chain(struct ItemMenuPart **parts);
void copy_display_defaults_to_menu_parts(void *unused, MenuDisplayNode *owner, MenuDisplayBlock *patch_data,
                   DisplayPositionWords *aux_data);
void initialize_object_destination_fields(TextEditorChild *child, struct ItemMenuPart **parts);
void initialize_selection_child_type(TextEditorChild *child, ObjectNodeHeader *parent, s32 type_code, char *text);
void initialize_selection_child_state(TextEditorChild *child, ObjectNodeHeader *parent, s32 type, char *text);
s32 allocate_menu_part_handle(TextEditorChild *child);
void release_menu_part_handle(struct ItemMenuPart **parts);
void remove_selection_child_object(ObjectNodeHeader *object);
void update_text_editor_selection(TextEditorChild *menu);
#endif
