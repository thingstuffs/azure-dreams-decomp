/* Thicken dots, stroke tips and tight turns in a font glyph, then blend each row into a 12 by 16 catalog tile. */
#include "common.h"
#include "shared/scratchpad.h"
#include "town/menu.h"
#include "town/menu/catalog.h"
#include "town/data.h"
#include "sdk/libapi.h"

enum CatalogGlyphLayout {
    GLYPH_OVERRIDE_CODE = 0x81F1,
    GLYPH_FONT_ROWS = 15,
    GLYPH_CELL_ROWS = 16,
    GLYPH_ROW_PAIRS = 8,
    GLYPH_GRID_STRIDE = GLYPH_ROW_PAIRS + 2,
    GLYPH_GRID_BYTES = (GLYPH_CELL_ROWS + 2) * GLYPH_GRID_STRIDE,
    GLYPH_OUTPUT_WORDS = 3,
    PIXELS_PER_WORD = 4,
    BITS_PER_PIXEL = 4,
    GLYPH_LAST_COLUMN = GLYPH_OUTPUT_WORDS * PIXELS_PER_WORD - 1,

    GLYPH_LOW_NIBBLE = 0,
    GLYPH_HIGH_NIBBLE = 1,
    GLYPH_LEFT = 0,
    GLYPH_RIGHT = 1,
    GLYPH_LEFT_MASK = 0xF0,
    GLYPH_RIGHT_MASK = 0x0F,
    GLYPH_THICK = 2,
    GLYPH_LEVELS = 3  /* blank, original stroke, thickened stroke */
};

#define GLYPH_PAIR_OFFSET(row, pair) ((row) * GLYPH_GRID_STRIDE + (pair))

static __inline__ void unpack_glyph_bit(FilteredGlyphScratch *scratch, int pair, int low_bit, int nibble) {
    u8 pixels = scratch->pixels[pair];

    if ((scratch->packed_glyph_pixels >> (low_bit + nibble)) & 1) {
        pixels |= 1 << (nibble * BITS_PER_PIXEL);
    }
    scratch->pixels[pair] = pixels;
}

/* The low byte supplies the first four pairs. In each byte higher bits lie farther left.
 * The high nibble holds the left pixel of each pair, the low nibble the right. */
static __inline__ void unpack_row_bits(FilteredGlyphScratch *scratch, s16 nibble) {
    unpack_glyph_bit(scratch, 0, 6, nibble);
    unpack_glyph_bit(scratch, 1, 4, nibble);
    unpack_glyph_bit(scratch, 2, 2, nibble);
    unpack_glyph_bit(scratch, 3, 0, nibble);
    unpack_glyph_bit(scratch, 4, 14, nibble);
    unpack_glyph_bit(scratch, 5, 12, nibble);
    unpack_glyph_bit(scratch, 6, 10, nibble);
    unpack_glyph_bit(scratch, 7, 8, nibble);
}

/* Bit positions around the center pixel. Bits 7 and 0 are adjacent.
 *     7 6 5
 *     0 . 4
 *     1 2 3
 */
enum GlyphNeighborBit {
    GLYPH_W = 0, GLYPH_SW = 1, GLYPH_S = 2, GLYPH_SE = 3,
    GLYPH_E = 4, GLYPH_NE = 5, GLYPH_N = 6, GLYPH_NW = 7,
    GLYPH_DIRECTIONS = 8
};

/* Measure x from the left pixel of the current pair. The shift takes -1
 * to the previous byte and 2 to the next. Odd x selects the low nibble. */
static __inline__ int glyph_pixel_is_set(FilteredGlyphScratch *scratch, int x, int dy) {
    return (scratch->grid_cursor[GLYPH_PAIR_OFFSET(dy, x >> 1)] &
            ((x & 1) ? GLYPH_RIGHT_MASK : GLYPH_LEFT_MASK)) != 0;
}

static __inline__ void count_glyph_neighbor(FilteredGlyphScratch *scratch, int x, int dy, int bit) {
    if (glyph_pixel_is_set(scratch, x, dy)) {
        scratch->neighbor_mask |= 1 << bit;
        scratch->neighbor_count++;
    }
}

/* The copy has no border. Leave the other pixel in its pair intact. */
static __inline__ void thicken_pixel(FilteredGlyphScratch *scratch, int x, int dy) {
    u8 *pair = &scratch->cell_cursor[dy * GLYPH_ROW_PAIRS + (x >> 1)];

    if (x & 1) {
        *pair = (*pair & GLYPH_LEFT_MASK) | GLYPH_THICK;
    } else {
        *pair = (*pair & GLYPH_RIGHT_MASK) | (GLYPH_THICK << BITS_PER_PIXEL);
    }
}

/* A single neighbor is known by its mask. The two-neighbor loop visits bit numbers. */
static __inline__ void thicken_only_neighbor(FilteredGlyphScratch *scratch, int x) {
    switch (scratch->neighbor_mask) {
    case 1 << GLYPH_NW: thicken_pixel(scratch, x - 1, -1); break;
    case 1 << GLYPH_N: thicken_pixel(scratch, x, -1); break;
    case 1 << GLYPH_NE: thicken_pixel(scratch, x + 1, -1); break;
    case 1 << GLYPH_W: thicken_pixel(scratch, x - 1, 0); break;
    case 1 << GLYPH_E: thicken_pixel(scratch, x + 1, 0); break;
    case 1 << GLYPH_SW: thicken_pixel(scratch, x - 1, 1); break;
    case 1 << GLYPH_S: thicken_pixel(scratch, x, 1); break;
    case 1 << GLYPH_SE: thicken_pixel(scratch, x + 1, 1); break;
    }
}

static __inline__ void thicken_neighbor_by_bit(FilteredGlyphScratch *scratch, int x, int bit) {
    switch (bit) {
    case GLYPH_NW: thicken_pixel(scratch, x - 1, -1); break;
    case GLYPH_N: thicken_pixel(scratch, x, -1); break;
    case GLYPH_NE: thicken_pixel(scratch, x + 1, -1); break;
    case GLYPH_W: thicken_pixel(scratch, x - 1, 0); break;
    case GLYPH_E: thicken_pixel(scratch, x + 1, 0); break;
    case GLYPH_SW: thicken_pixel(scratch, x - 1, 1); break;
    case GLYPH_S: thicken_pixel(scratch, x, 1); break;
    case GLYPH_SE: thicken_pixel(scratch, x + 1, 1); break;
    }
}

static __inline__ void thicken_stroke(FilteredGlyphScratch *scratch, int x) {
    switch (scratch->neighbor_count) {
    case 0: /* Isolated dot. */
        thicken_pixel(scratch, x, 0);
        break;
    case 1: /* Stroke tip and its neighbor. */
        thicken_pixel(scratch, x, 0);
        thicken_only_neighbor(scratch, x);
        break;
    case 2: {
        s16 bit;
        u16 gap;

        for (bit = 0; bit < GLYPH_DIRECTIONS - 1; bit++) {
            if ((scratch->neighbor_mask >> bit) & 1) {
                break;
            }
        }
        scratch->first_neighbor = bit++;
        for (; bit < GLYPH_DIRECTIONS; bit++) {
            if ((scratch->neighbor_mask >> bit) & 1) {
                break;
            }
        }
        scratch->second_neighbor = bit;

        /* Thicken tight turns. Gaps of 1, 2, 6 or 7 span at most two steps around the ring. */
        gap = scratch->second_neighbor - scratch->first_neighbor;
        if (gap >= 3 && gap <= 5) {
            break;
        }

        thicken_pixel(scratch, x, 0);
        for (bit = 0; bit < GLYPH_DIRECTIONS; bit++) {
            if ((scratch->neighbor_mask >> bit) & 1) {
                thicken_neighbor_by_bit(scratch, x, bit);
            }
        }
        break;
    }
    default:
        break;
    }
}

/* For a set pixel, count its eight neighbors and mark their directions to decide which strokes to thicken. */
static __inline__ void filter_glyph_pixel(FilteredGlyphScratch *scratch, int x) {
    if (!glyph_pixel_is_set(scratch, x, 0)) {
        return;
    }

    scratch->neighbor_mask = 0;
    scratch->neighbor_count = 0;
    count_glyph_neighbor(scratch, x - 1, -1, GLYPH_NW);
    count_glyph_neighbor(scratch, x, -1, GLYPH_N);
    count_glyph_neighbor(scratch, x + 1, -1, GLYPH_NE);
    count_glyph_neighbor(scratch, x - 1, 0, GLYPH_W);
    count_glyph_neighbor(scratch, x + 1, 0, GLYPH_E);
    count_glyph_neighbor(scratch, x - 1, 1, GLYPH_SW);
    count_glyph_neighbor(scratch, x, 1, GLYPH_S);
    count_glyph_neighbor(scratch, x + 1, 1, GLYPH_SE);

    thicken_stroke(scratch, x);
}

static __inline__ void put_glyph_blend(FilteredGlyphScratch *scratch, unsigned x, int index) {
    scratch->out_words[x / PIXELS_PER_WORD] |=
        catalog_glyph_blend_table[index] << ((x % PIXELS_PER_WORD) * BITS_PER_PIXEL);
}

/* On both sides of a group, the outer pixel selects the table row. */
static __inline__ void blend_glyph_edge(FilteredGlyphScratch *scratch, unsigned x, int outer, int inner) {
    int index = scratch->pixels[outer] * GLYPH_LEVELS + scratch->pixels[inner];

    put_glyph_blend(scratch, x, index);
}

/* Four pixels A B C D give three blends, or two at the right end of the row. The left edge uses A then B,
 * the middle uses the sum of B and C, and the right edge uses D then C. */
static __inline__ void blend_glyph_group(FilteredGlyphScratch *scratch, unsigned x) {
    int middle_index;

    scratch->packed_glyph_pixels = *scratch->cell_words++;
    scratch->pixels[0] = (scratch->packed_glyph_pixels >> 4) & 0xF;
    scratch->pixels[1] = scratch->packed_glyph_pixels & GLYPH_RIGHT_MASK;
    blend_glyph_edge(scratch, x, 0, 1);

    scratch->pixels[2] = scratch->packed_glyph_pixels >> 12;
    middle_index = (scratch->pixels[1] + scratch->pixels[2]) * 2;
    put_glyph_blend(scratch, x + 1, middle_index);

    scratch->pixels[3] = (scratch->packed_glyph_pixels >> 8) & GLYPH_RIGHT_MASK;
    if (x + 2 < GLYPH_LAST_COLUMN) {
        blend_glyph_edge(scratch, x + 2, 3, 2);
    }
}

/* Build a 12 by 16 catalog tile. Return the cache slot, or null if the font lookup fails. */
s16 *build_filtered_catalog_glyph(s32 char_code, s16 *destination) {
    u8 frame_pad[32]; /* BYTES: Removing this halves the stack frame without changing the glyph. */
    s16 index;
    s16 column;
    FilteredGlyphScratch *scratch = (FilteredGlyphScratch *)0x1F800000;
    u16 glyph_code = char_code;
    s32 glyph_addr = Krom2RawAdd(glyph_code);

    /* Save the lookup result even on failure. Only a valid code can use the override. */
    scratch->source = (u16 *)glyph_addr;
    if (glyph_addr == KROM_GLYPH_MISSING) {
        return NULL;
    }
    if (glyph_code == GLYPH_OVERRIDE_CODE) {
        scratch->source = catalog_override_glyph;
    }

    /* The empty border lets the same neighbor test work at every edge. */
    scratch->grid_cursor = scratch->grid;
    for (index = 0; index < GLYPH_GRID_BYTES; index++) {
        *scratch->grid_cursor++ = 0;
    }

    /* Expand the 15 font rows into pixel pairs. Row 16 stays blank. */
    scratch->grid_cursor = &scratch->grid[GLYPH_GRID_STRIDE];
    for (index = 0; index < GLYPH_FONT_ROWS; index++) {
        scratch->packed_glyph_pixels = *scratch->source++;
        for (column = 0; column < GLYPH_ROW_PAIRS; column++) {
            scratch->pixels[column] = 0;
        }
        for (column = GLYPH_HIGH_NIBBLE; column >= GLYPH_LOW_NIBBLE; column--) {
            unpack_row_bits(scratch, column);
        }
        *scratch->grid_cursor++ = 0;
        for (column = 0; column < GLYPH_ROW_PAIRS; column++) {
            *scratch->grid_cursor++ = scratch->pixels[column];
        }
        *scratch->grid_cursor++ = 0;
    }

    /* Copy just the interior. The grid stays unchanged for every neighbor test. */
    scratch->cell_cursor = scratch->cell.pairs;
    for (index = 1; index <= GLYPH_CELL_ROWS; index++) {
        for (column = 1; column <= GLYPH_ROW_PAIRS; column++) {
            *scratch->cell_cursor++ = scratch->grid[GLYPH_PAIR_OFFSET(index, column)];
        }
    }

    /* Strengthen dots, stroke tips and tight turns in the copy. */
    scratch->cell_cursor = scratch->cell.pairs;
    for (index = 1; index <= GLYPH_CELL_ROWS; index++) {
        for (column = 1; column <= GLYPH_ROW_PAIRS; column++) {
            scratch->grid_cursor = &scratch->grid[GLYPH_PAIR_OFFSET(index, column)];
            filter_glyph_pixel(scratch, GLYPH_LEFT);
            filter_glyph_pixel(scratch, GLYPH_RIGHT);
            scratch->cell_cursor++;
        }
    }

    /* Pack eleven blends into three words and leave the rightmost pixel blank. */
    scratch->cell_words = scratch->cell.words;
    scratch->out = destination;
    for (index = 0; index < GLYPH_CELL_ROWS; index++) {
        for (column = 0; column < GLYPH_OUTPUT_WORDS; column++) {
            scratch->out_words[column] = 0;
        }

        blend_glyph_group(scratch, 0);
        blend_glyph_group(scratch, 3);
        blend_glyph_group(scratch, 6);
        blend_glyph_group(scratch, 9);
        scratch->out_words[GLYPH_OUTPUT_WORDS - 1] &= 0x0FFF;

        for (column = 0; column < GLYPH_OUTPUT_WORDS; column++) {
            *scratch->out++ = scratch->out_words[column];
        }
    }

    /* Overwrite the last three words to leave a blank bottom row. */
    scratch->out -= GLYPH_OUTPUT_WORDS;
    for (index = 0; index < GLYPH_OUTPUT_WORDS; index++) {
        *scratch->out++ = 0;
    }
    scratch->out = destination;
    return destination;
}
