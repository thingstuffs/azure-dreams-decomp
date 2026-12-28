#ifndef ENGINE_TEXT_H
#define ENGINE_TEXT_H
struct ResourceTransitionBody;
struct ObjectNodeHeader;
/* Prototypes of the functions defined in src/engine/text/. */

#include "common.h"

struct SpritePartTexture;
struct RECT;

/* alloc_parsed_string.c */
void *alloc_parsed_string(char *text, int parse_arg);
void *func_8004E928(char *text, int parse_arg);

/* build_positioned_text_glyphs.c */
union CommandSlot *build_positioned_text_glyphs(struct SpritePartTexture *glyphs, char *text, s32 style);

/* decode_glyph_fields.c */
struct SpritePartTexture *decode_glyph_fields(struct SpritePartTexture *glyph, s32 code);

/* initialize_styled_glyph_rectangle.c */
void initialize_styled_glyph_rectangle(s32 data_id, s32 style_flags, struct SpritePartTexture *glyph);

/* draw_double_byte_text.c */
void draw_double_byte_text(u8 *text, s16 start_x, s16 start_y);

/* fill_string_tail_and_detect_zero.c */
s32 fill_string_tail_and_detect_zero(u8 *buffer, s32 pair_count);

/* fill_string_tail_and_detect_zero_second.c */
char *fill_wide_string_tail(char *dst, s32 field_width);

/* format_decimal_field_space_padded.c */
void format_decimal_field_space_padded(s32 value, s32 width, char *buf);

/* format_int_zero_padded.c */
char *format_int_zero_padded(int value, unsigned short width, char *buf);

/* format_reversed_unsigned_decimal.c */
char *format_reversed_unsigned_decimal(u32 value, s32 width, char *buf, s32 pad);

/* get_glyph_vram_rectangle.c */
void get_glyph_vram_rectangle(s32 rect_id, struct RECT *vram_rect);

/* is_sound_mode_unblocked.c */
s32 is_sound_mode_unblocked(void);

/* remap_flagged_string_bytes.c */
char *convert_string_digits_to_small_glyphs(char *string);

/* set_glyph_style_index.c */
void set_style_for_tagged_glyph_entries(struct SpritePartTexture *entries, s32 process_arg);

/* set_object_and_global_removal_flag.c */
void set_object_and_global_removal_flag(struct ObjectNodeHeader *node);

/* set_object_and_global_removal_flag_second.c */
void report_task_done_and_remove_node(struct ResourceTransitionBody *body);

/* string_has_non_whitespace.c */
s32 has_byte_other_than_space_or_newline(u8 *text);

/* write_char_pair.c */
char *write_char_pair(char *buffer, char *code, s32 slot_index);

/* Functions and data declared for other files. */
#include "shared/gpu_packets.h"
#include "shared/menu_display.h"
void init_menu_display_node_from_defaults(MenuDisplayNode *entity, MenuDisplayBlock *main_data, StorageVector *aux_data);

/* Flags per byte value: bits 0x10 and 0x20 select range A, 0x40 range B, 0x80 range C. */
/* glyph_code_flags: where the picture of a character lies */
#define GLYPH_DIGIT 0x10
#define GLYPH_ASCII 0x20
#define GLYPH_KATAKANA 0x40
#define GLYPH_FROM_TABLE 0x80 /* packed_glyph_rectangles holds place and size: small signs in place of the lower case letters */

/* Small signs */
#define GLYPH_SMALL_DIGITS 'a' /* the ten digits, 'a' to 'j' */
#define GLYPH_SMALL_PLUS 'k'
#define GLYPH_SMALL_MINUS 'l'
#define GLYPH_ITEM_IN_USE 'y'
#define GLYPH_BAD_MARK 'z' /* a cursed item, a familiar without HP */

extern u8 glyph_code_flags[0x100];

#endif
