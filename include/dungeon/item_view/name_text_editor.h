#ifndef DUNGEON_ITEM_VIEW_NAME_TEXT_EDITOR_H
#define DUNGEON_ITEM_VIEW_NAME_TEXT_EDITOR_H
struct ItemMenuPart;
#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "slus/display_commands.h"
#include "sdk/memory.h"
#include "sdk/strcpy.h"

/* The player name uses the familiar layout too. */
enum EditorNameLayout { EDITOR_ITEM_NAME_LAYOUT = 0, EDITOR_FAMILIAR_NAME_LAYOUT = 1 };

/* The selection editor embeds its display head and owns a separate four-part pool. */
typedef struct TextEditorChild {
    s32 open_step;
    s32 repeat_ticks;
    s32 selection;
    s32 item_category;
    s32 list_index; /* EditorNameLayout */
    char *text;
    u8 pad_18[4];
    ObjectNodeHeader *parent;
    ColorCommand variant_marker;
    ColorCommand selection_marker;
    MenuDisplayBlock block;
    StorageVector vector;
    ItemMenuDisplayPosition part_vector;
    ItemMenuDisplayLinks display;
    struct ItemMenuPart **parts;
    void *part_pool; /* the parts' pool handle: alloc_pointer_pool stores it, flag_object_for_removal releases it */
} TextEditorChild;
#include "slus.h"
extern u8 text_editor_pair_limits[9];
#include "shared/audio_commands.h"
#include "engine/text.h"
extern s32 text_editor_variant_marker_color;
extern u8 menu_selection_chain_indices[5];

extern void *text_editor_window_record_lists[2];
#include "engine/graphics.h"
#include "dungeon/menu.h"
extern u8 text_editor_empty_pair[12];
void position_text_editor_cursor(struct ItemMenuPart **parts, s32 index);
s32 wrap_text_editor_selection(s32 input_value, s32 selection, s32 lookup_index);
void rebuild_label_glyphs(struct ItemMenuPart **parts, char *text);
void update_menu_selection_from_input(TextEditorChild *menu);
void move_text_editor_selection_back(ObjectNodeHeader *node);
void clear_text_editor_and_reset_cursor(ObjectNodeHeader *objectAddress);
void step_menu_open_animation(TextEditorChild *editor);
ColorCommand *init_variant_packet(ColorCommand *packet, s32 variant);
void init_text_editor_cursor_marker(ColorCommand *packet);
struct ItemMenuPart *build_menu_selection_chain(struct ItemMenuPart **parts);
void copy_display_defaults_to_menu_parts(void *unused, ItemMenuDisplayLinks *links, MenuDisplayBlock *block,
                                         StorageVector *position);
void init_text_editor_display_parts(TextEditorChild *child, struct ItemMenuPart **parts);
void init_text_editor_child(TextEditorChild *child, ObjectNodeHeader *parent, s32 type_code, char *text);
void init_selection_child_state(TextEditorChild *child, ObjectNodeHeader *parent, s32 type, char *text);
s32 alloc_text_editor_parts(TextEditorChild *child);
void release_menu_part_handle(struct ItemMenuPart **parts);
void remove_selection_child_object(ObjectNodeHeader *object);
void update_text_editor_selection(TextEditorChild *menu);
#endif
