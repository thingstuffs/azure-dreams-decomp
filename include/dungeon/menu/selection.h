#ifndef DUNGEON_OVL_1831370_H
#define DUNGEON_OVL_1831370_H
struct ItemMenuPart;
struct DisplayPositionWords;
#include "common.h"
#include "shared/menu_display.h"
#include "m2c_compat.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
struct ObjectNodeHeader;
typedef struct ovl_1831370_81811508_S_80026508_0 {
    u8 pad_00[0x8];
    s32 unk_08;
    u8 pad_0C[0x4];
    s32 unk_10;
    u8 pad_14[0x5C];
    struct ItemMenuPart **unk_70;
} ovl_1831370_81811508_S_80026508_0;
typedef struct {
    u8 unk0;
    s8 unk1;
    s8 unk2;
    s8 unk3;
    s32 unk4;
    s8 pad8[2];
    s8 unkA;
    s8 unkB;
} ovl_1831370_81811708_Packet;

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
    ovl_1831370_81811708_Packet variant_marker;
    ovl_1831370_81811708_Packet selection_marker;
    MenuDisplayBlock block;
    DisplayPositionWords vector;
    DisplayPositionWords part_vector;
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
extern void set_menu_part_vectors(struct ItemMenuPart **entries, struct DisplayPositionWords *value, s32 count);
#include "engine/graphics.h"
#include "dungeon/menu.h"
extern int D_800814A0;
extern u8 text_editor_empty_pair[12];
void position_text_editor_cursor(struct ItemMenuPart **parts, s32 index);
s32 wrap_text_editor_selection(s32 input_value, s32 target, s32 lookup_index);
void rebuild_label_glyphs(struct ItemMenuPart **parts, char *text);
void update_menu_selection_from_input(TextEditorChild *menu);
void move_text_editor_selection_back(s32 object_addr);
void clear_object_buffer_and_state(void *objectAddress);
void step_menu_open_animation(TextEditorChild *step);
void *initialize_variant_packet(ovl_1831370_81811708_Packet *packet, s32 variant);
void set_descriptor_fields_and_flag(void *descriptor);
S_800491F4 *build_menu_selection_chain(S_800491F4 **value);
void copy_display_defaults_to_menu_parts(void *unused, MenuDisplayNode *owner, MenuDisplayBlock *patch_data,
                   DisplayPositionWords *aux_data);
void initialize_object_destination_fields(TextEditorChild *child, struct ItemMenuPart **parts);
void initialize_selection_child_type(TextEditorChild *child, ObjectNodeHeader *parent, s32 type_code, char *text);
void initialize_selection_child_state(void *state, ObjectNodeHeader *parent, s32 type, char *text);
s32 allocate_menu_part_handle(TextEditorChild *child);
void release_menu_part_handle(struct ItemMenuPart **parts);
void remove_selection_child_object(ObjectNodeHeader *object);
void update_text_editor_selection(TextEditorChild *menu);
#endif
