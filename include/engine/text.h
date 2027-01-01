#ifndef ENGINE_TEXT_H
#define ENGINE_TEXT_H
struct ResourceTransitionBody;
struct ObjectNodeHeader;
/* Prototypes of the functions defined in src/engine/text/. */

#include "common.h"

struct SpritePartTexture;
struct RECT;

/* alloc_parsed_string.c */
void *alloc_parsed_string(char *text, int style);

/* build_positioned_text_glyphs.c */
union CommandSlot *build_positioned_text_glyphs(struct SpritePartTexture *glyphs, char *text, s32 style);

/* decode_glyph_fields.c */
struct SpritePartTexture *decode_glyph_fields(struct SpritePartTexture *glyph, s32 code);

/* initialize_styled_glyph_rectangle.c */
void init_styled_glyph_rectangle(s32 glyph_id, s32 style_flags, struct SpritePartTexture *glyph);

/* draw_double_byte_text.c */
void draw_double_byte_text(u8 *text, s16 start_x, s16 start_y);

/* fill_string_tail_and_detect_zero.c */
s32 fill_string_tail_and_detect_zero(u8 *buffer, s32 pair_count);

/* fill_wide_string_tail.c */
char *fill_wide_string_tail(char *dst, s32 field_width);

/* format_decimal_field_space_padded.c */
void format_decimal_field_space_padded(s32 value, s32 width, char *buf);

/* format_int_zero_padded.c */
char *format_int_zero_padded(int value, unsigned short width, char *buf);

/* format_reversed_unsigned_decimal.c */
enum DecimalPadding {
    DECIMAL_PAD_SPACE = ' ',
    DECIMAL_PAD_ZERO = '0'
};
char *format_reversed_unsigned_decimal(u32 value, s32 width, char *buf, s32 pad);

/* get_glyph_vram_rectangle.c */
void compute_glyph_vram_rectangle(s32 rect_id, struct RECT *vram_rect);

/* is_sound_mode_unblocked.c */
s32 is_sound_mode_unblocked(void);

/* convert_string_digits_to_small_glyphs.c */
char *convert_string_digits_to_small_glyphs(char *string);

/* set_style_for_tagged_glyph_entries.c */
void set_style_for_tagged_glyph_entries(struct SpritePartTexture *entries, s32 style_index);

/* set_object_and_global_removal_flag.c */
void set_object_and_global_removal_flag(struct ObjectNodeHeader *node);

/* report_task_done_and_remove_node.c */
void report_task_done_and_remove_node(struct ResourceTransitionBody *body);

/* has_byte_other_than_space_or_newline.c */
s32 has_byte_other_than_space_or_newline(u8 *text);

/* write_char_pair.c */
char *write_char_pair(char *buffer, char *code, s32 slot_index);

#include "shared/gpu_packets.h"
#include "shared/menu_display.h"
void init_menu_display_node_from_defaults(MenuDisplayNode *entity, MenuDisplayBlock *block, StorageVector *vector);

/* Digit and ASCII flags share an 8x8 grid. Katakana uses different rows. Table glyphs supply position and size.
 * With none of these flags, the rectangle stays unchanged. */
/* glyph_code_flags: where the picture of a character lies */
enum GlyphCodeFlags {
    GLYPH_DIGIT = 0x10,
    GLYPH_ASCII = 0x20,
    GLYPH_KATAKANA = 0x40,
    GLYPH_FROM_TABLE = 0x80, /* packed_glyph_rectangles holds place and size: small signs in place of the lower case letters */
};

/* Small signs */
#define GLYPH_SMALL_DIGITS 'a' /* the ten digits, 'a' to 'j' */
#define GLYPH_SMALL_PLUS 'k'
#define GLYPH_SMALL_MINUS 'l'
#define GLYPH_ITEM_IN_USE 'y'
#define GLYPH_BAD_MARK 'z' /* a cursed item, a familiar without HP */

extern u8 glyph_code_flags[0x100];

/* Initial style passed to the positioned and fullwidth glyph builders selects the text palette. */
enum GlyphStyle {
    GLYPH_BASE_STYLE = 0, /* Use the default glyph palette until the text specifies another style */
    GLYPH_LABEL_STYLE = 1, /* Labels, gauges and card messages, in the foreground color */
    GLYPH_REDUCED_STYLE = 3, /* Decreased stats, and the monsters from town slot 65 on */
    GLYPH_IDENTIFICATION_STYLE = 4, /* Distinguish items with pending identification and show increased stats */
    GLYPH_MARKED_STYLE = 6, /* Highlighted: marked items and the label that turns */
    GLYPH_SHOP_BUTTON_STYLE = 7, /* Distinguish the shop payment button from normal item names */
    GLYPH_LABEL_SHADOW_STYLE = 0x90, /* Draw an offset shadow copy of a slot label */
};

/* write_char_pair and the name entry grid use a fixed byte width for a fullwidth character. */
#define TEXT_CELL_BYTES 2 /* Advance by one fullwidth character when reading or writing a text cell */

/* Fullwidth digits and Latin letters share a Shift JIS lead byte. */
#define FULLWIDTH_ALNUM_LEAD 0x82 /* Introduce a fullwidth digit or Latin letter before its trail byte */

/* The card text builders and choice handlers pass these style indices to the glyph routines. */
enum CardTextStyle {
    CARD_TEXT_SELECTED = 0, /* Apply the selected palette to the glyphs of the chosen word */
    CARD_TEXT_NORMAL = 1, /* Normal palette of card text */
};

/* Text palettes share a VRAM row with an alternate bank used for fullwidth glyphs. */
enum GlyphPaletteLocation {
    GLYPH_ALTERNATE_CLUT_X = 128, /* X of the second set of text palettes */
    GLYPH_CLUT_ROW = 498, /* Start the glyph palettes on this row in video memory */
    GLYPH_BASE_CLUT = 0x7C80, /* Use the palette at X zero on the glyph palette row for labels */
};

/* The glyph style argument selects a palette and controls blending of positioned glyphs. */
enum GlyphStyleBits {
    GLYPH_STYLE_INDEX_MASK = 0xF, /* Select the palette within the current glyph bank */
    GLYPH_STYLE_ALTERNATE = 0x10, /* Select the alternate palette bank for this glyph */
    GLYPH_STYLE_SEMI_TRANS = 0x80, /* Set the semi-transparency bit on the textured glyph quad */
    GLYPH_STYLE_BLEND_MASK = 0x300, /* Copy the style blend rate into texture page bits 5 and 6 */
};

/* The glyph builders use different texture pages for small and fullwidth characters. */
enum GlyphTexturePage {
    GLYPH_PAGE_SMALL = 0xF, /* Use the small glyph texture page before adding the blend rate */
    GLYPH_PAGE_FULLWIDTH = 0x1F, /* Use the fullwidth glyph page for the rectangle selected by glyph ID */
};

#endif
