#include "common.h"
#include "shared/scratchpad.h"
#include "town/menu.h"
#include "town/menu/catalog.h"
#include "town/data.h"
#include "sdk/libapi.h"

/* Builds a filtered 4-bit glyph bitmap for the requested character. */
s16 *build_filtered_catalog_glyph(s32 char_code, s16 *destination) {
    u8 frame_pad[32];
    s16 row;
    s16 col;
    s16 neighbor_bit;
    FilteredGlyphScratch *scratch;
    s32 glyph_code;
    s32 glyph_addr;
    u8 pixel_pair_0;
    u8 pixel_pair_1;
    u8 pixel_pair_2;
    u8 pixel_pair_3;
    u8 pixel_pair_4;
    u8 pixel_pair_5;
    u8 pixel_pair_6;
    u8 pixel_pair_7;
    u16 gap_offset;

    scratch = (FilteredGlyphScratch *)0x1F800000;
    glyph_code = char_code & 0xFFFF;
    glyph_addr = Krom2RawAdd(glyph_code);
    scratch->source = (u16 *)glyph_addr;
    if (glyph_addr == -1) {
        return 0;
    }
    if (glyph_code == 0x81F1) {
        scratch->source = catalog_override_glyph;
    }

    scratch->grid_cursor = scratch->grid;
    for (row = 0; row < 180; row++) {
        *scratch->grid_cursor++ = 0;
    }

    scratch->grid_cursor = &scratch->grid[10];
    for (row = 0; row < 15; row++) {
        scratch->word = *scratch->source++;
        for (col = 0; col < 8; col++) {
            scratch->pixels[col] = 0;
        }
        for (col = 1; col >= 0; col--) {
            pixel_pair_0 = scratch->pixels[0];
            if ((scratch->word >> (col + 6)) & 1)
                pixel_pair_0 |= 1 << (col * 4);
            scratch->pixels[0] = pixel_pair_0;
            pixel_pair_1 = scratch->pixels[1];
            if ((scratch->word >> (col + 4)) & 1)
                pixel_pair_1 |= 1 << (col * 4);
            scratch->pixels[1] = pixel_pair_1;
            pixel_pair_2 = scratch->pixels[2];
            if ((scratch->word >> (col + 2)) & 1)
                pixel_pair_2 |= 1 << (col * 4);
            scratch->pixels[2] = pixel_pair_2;
            pixel_pair_3 = scratch->pixels[3];
            if ((scratch->word >> col) & 1)
                pixel_pair_3 |= 1 << (col * 4);
            scratch->pixels[3] = pixel_pair_3;
            pixel_pair_4 = scratch->pixels[4];
            if ((scratch->word >> (col + 14)) & 1)
                pixel_pair_4 |= 1 << (col * 4);
            scratch->pixels[4] = pixel_pair_4;
            pixel_pair_5 = scratch->pixels[5];
            if ((scratch->word >> (col + 12)) & 1)
                pixel_pair_5 |= 1 << (col * 4);
            scratch->pixels[5] = pixel_pair_5;
            pixel_pair_6 = scratch->pixels[6];
            if ((scratch->word >> (col + 10)) & 1)
                pixel_pair_6 |= 1 << (col * 4);
            scratch->pixels[6] = pixel_pair_6;
            pixel_pair_7 = scratch->pixels[7];
            if ((scratch->word >> (col + 8)) & 1)
                pixel_pair_7 |= 1 << (col * 4);
            scratch->pixels[7] = pixel_pair_7;
        }
        *scratch->grid_cursor++ = 0;
        for (col = 0; col < 8; col++) {
            *scratch->grid_cursor++ = scratch->pixels[col];
        }
        *scratch->grid_cursor++ = 0;
    }

    scratch->cell_cursor = scratch->cell.pairs;
    for (row = 1; row < 17; row++) {
        for (col = 1; col < 9; col++) {
            *scratch->cell_cursor++ = scratch->grid[row * 10 + col];
        }
    }

    scratch->cell_cursor = scratch->cell.pairs;
    for (row = 1; row < 17; row++) {
        for (col = 1; col < 9; col++) {
            scratch->grid_cursor = &scratch->grid[row * 10 + col];

            if (scratch->grid_cursor[0] & 0xF0) {
                scratch->neighbor_mask = 0;
                scratch->neighbor_count = 0;
                if (scratch->grid_cursor[-11] & 0x0F) {
                    scratch->neighbor_mask |= 0x80;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[-10] & 0xF0) {
                    scratch->neighbor_mask |= 0x40;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[-10] & 0x0F) {
                    scratch->neighbor_mask |= 0x20;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[-1] & 0x0F) {
                    scratch->neighbor_mask |= 0x01;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[0] & 0x0F) {
                    scratch->neighbor_mask |= 0x10;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[9] & 0x0F) {
                    scratch->neighbor_mask |= 0x02;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[10] & 0xF0) {
                    scratch->neighbor_mask |= 0x04;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[10] & 0x0F) {
                    scratch->neighbor_mask |= 0x08;
                    scratch->neighbor_count++;
                }

                switch (scratch->neighbor_count) {
                case 0:
                    scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0x0F) | 0x20;
                    break;
                case 1:
                    scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0x0F) | 0x20;
                    switch (scratch->neighbor_mask) {
                    case 0x80:
                        scratch->cell_cursor[-9] = (scratch->cell_cursor[-9] & 0xF0) | 2;
                        break;
                    case 0x40:
                        scratch->cell_cursor[-8] = (scratch->cell_cursor[-8] & 0x0F) | 0x20;
                        break;
                    case 0x20:
                        scratch->cell_cursor[-8] = (scratch->cell_cursor[-8] & 0xF0) | 2;
                        break;
                    case 0x01:
                        scratch->cell_cursor[-1] = (scratch->cell_cursor[-1] & 0xF0) | 2;
                        break;
                    case 0x10:
                        scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0xF0) | 2;
                        break;
                    case 0x02:
                        scratch->cell_cursor[7] = (scratch->cell_cursor[7] & 0xF0) | 2;
                        break;
                    case 0x04:
                        scratch->cell_cursor[8] = (scratch->cell_cursor[8] & 0x0F) | 0x20;
                        break;
                    case 0x08:
                        scratch->cell_cursor[8] = (scratch->cell_cursor[8] & 0xF0) | 2;
                        break;
                    }
                    break;
                case 2:
                    for (neighbor_bit = 0; neighbor_bit < 7; neighbor_bit++) {
                        if ((scratch->neighbor_mask >> neighbor_bit) & 1)
                            break;
                    }
                    scratch->first_neighbor = neighbor_bit++;
                    for (; neighbor_bit < 8; neighbor_bit++) {
                        if ((scratch->neighbor_mask >> neighbor_bit) & 1)
                            break;
                    }
                    scratch->second_neighbor = neighbor_bit;
                    gap_offset = neighbor_bit - scratch->first_neighbor - 3;
                    if (gap_offset < 3)
                        break;

                    scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0x0F) | 0x20;
                    for (neighbor_bit = 0; neighbor_bit < 8; neighbor_bit++) {
                        if ((scratch->neighbor_mask >> neighbor_bit) & 1) {
                            switch (neighbor_bit) {
                            case 7:
                                scratch->cell_cursor[-9] = (scratch->cell_cursor[-9] & 0xF0) | 2;
                                break;
                            case 6:
                                scratch->cell_cursor[-8] = (scratch->cell_cursor[-8] & 0x0F) | 0x20;
                                break;
                            case 5:
                                scratch->cell_cursor[-8] = (scratch->cell_cursor[-8] & 0xF0) | 2;
                                break;
                            case 0:
                                scratch->cell_cursor[-1] = (scratch->cell_cursor[-1] & 0xF0) | 2;
                                break;
                            case 4:
                                scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0xF0) | 2;
                                break;
                            case 1:
                                scratch->cell_cursor[7] = (scratch->cell_cursor[7] & 0xF0) | 2;
                                break;
                            case 2:
                                scratch->cell_cursor[8] = (scratch->cell_cursor[8] & 0x0F) | 0x20;
                                break;
                            case 3:
                                scratch->cell_cursor[8] = (scratch->cell_cursor[8] & 0xF0) | 2;
                                break;
                            }
                        }
                    }
                    break;
                default:
                    break;
                }
            }

            if (scratch->grid_cursor[0] & 0x0F) {
                scratch->neighbor_mask = 0;
                scratch->neighbor_count = 0;
                if (scratch->grid_cursor[-10] & 0xF0) {
                    scratch->neighbor_mask |= 0x80;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[-10] & 0x0F) {
                    scratch->neighbor_mask |= 0x40;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[-9] & 0xF0) {
                    scratch->neighbor_mask |= 0x20;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[0] & 0xF0) {
                    scratch->neighbor_mask |= 0x01;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[1] & 0xF0) {
                    scratch->neighbor_mask |= 0x10;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[10] & 0xF0) {
                    scratch->neighbor_mask |= 0x02;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[10] & 0x0F) {
                    scratch->neighbor_mask |= 0x04;
                    scratch->neighbor_count++;
                }
                if (scratch->grid_cursor[11] & 0xF0) {
                    scratch->neighbor_mask |= 0x08;
                    scratch->neighbor_count++;
                }

                switch (scratch->neighbor_count) {
                case 0:
                    scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0xF0) | 2;
                    break;
                case 1:
                    scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0xF0) | 2;
                    switch (scratch->neighbor_mask) {
                    case 0x80:
                        scratch->cell_cursor[-8] = (scratch->cell_cursor[-8] & 0x0F) | 0x20;
                        break;
                    case 0x40:
                        scratch->cell_cursor[-8] = (scratch->cell_cursor[-8] & 0xF0) | 2;
                        break;
                    case 0x20:
                        scratch->cell_cursor[-7] = (scratch->cell_cursor[-7] & 0x0F) | 0x20;
                        break;
                    case 0x01:
                        scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0x0F) | 0x20;
                        break;
                    case 0x10:
                        scratch->cell_cursor[1] = (scratch->cell_cursor[1] & 0x0F) | 0x20;
                        break;
                    case 0x02:
                        scratch->cell_cursor[8] = (scratch->cell_cursor[8] & 0x0F) | 0x20;
                        break;
                    case 0x04:
                        scratch->cell_cursor[8] = (scratch->cell_cursor[8] & 0xF0) | 2;
                        break;
                    case 0x08:
                        scratch->cell_cursor[9] = (scratch->cell_cursor[9] & 0x0F) | 0x20;
                        break;
                    }
                    break;
                case 2:
                    for (neighbor_bit = 0; neighbor_bit < 7; neighbor_bit++) {
                        if ((scratch->neighbor_mask >> neighbor_bit) & 1)
                            break;
                    }
                    scratch->first_neighbor = neighbor_bit++;
                    for (; neighbor_bit < 8; neighbor_bit++) {
                        if ((scratch->neighbor_mask >> neighbor_bit) & 1)
                            break;
                    }
                    scratch->second_neighbor = neighbor_bit;
                    gap_offset = neighbor_bit - scratch->first_neighbor - 3;
                    if (gap_offset < 3)
                        break;

                    scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0xF0) | 2;
                    for (neighbor_bit = 0; neighbor_bit < 8; neighbor_bit++) {
                        if ((scratch->neighbor_mask >> neighbor_bit) & 1) {
                            switch (neighbor_bit) {
                            case 7:
                                scratch->cell_cursor[-8] = (scratch->cell_cursor[-8] & 0x0F) | 0x20;
                                break;
                            case 6:
                                scratch->cell_cursor[-8] = (scratch->cell_cursor[-8] & 0xF0) | 2;
                                break;
                            case 5:
                                scratch->cell_cursor[-7] = (scratch->cell_cursor[-7] & 0x0F) | 0x20;
                                break;
                            case 0:
                                scratch->cell_cursor[0] = (scratch->cell_cursor[0] & 0x0F) | 0x20;
                                break;
                            case 4:
                                scratch->cell_cursor[1] = (scratch->cell_cursor[1] & 0x0F) | 0x20;
                                break;
                            case 1:
                                scratch->cell_cursor[8] = (scratch->cell_cursor[8] & 0x0F) | 0x20;
                                break;
                            case 2:
                                scratch->cell_cursor[8] = (scratch->cell_cursor[8] & 0xF0) | 2;
                                break;
                            case 3:
                                scratch->cell_cursor[9] = (scratch->cell_cursor[9] & 0x0F) | 0x20;
                                break;
                            }
                        }
                    }
                    break;
                default:
                    break;
                }
            }

            scratch->cell_cursor++;
        }
    }

    scratch->cell_words = scratch->cell.words;
    scratch->out = destination;
    for (row = 0; row < 16; row++) {
        for (col = 0; col < 3; col++) {
            scratch->out_words[col] = 0;
        }

        scratch->word = *scratch->cell_words++;
        scratch->pixels[0] = (scratch->word >> 4) & 0xF;
        scratch->pixels[1] = scratch->word & 0xF;
        scratch->out_words[0] |= catalog_glyph_blend_table[scratch->pixels[0] * 3 + scratch->pixels[1]];
        scratch->pixels[2] = scratch->word >> 12;
        scratch->out_words[0] |= catalog_glyph_blend_table[(scratch->pixels[1] + scratch->pixels[2]) * 2] << 4;
        scratch->pixels[3] = (scratch->word >> 8) & 0xF;
        scratch->out_words[0] |= catalog_glyph_blend_table[scratch->pixels[3] * 3 + scratch->pixels[2]] << 8;

        scratch->word = *scratch->cell_words++;
        scratch->pixels[0] = (scratch->word >> 4) & 0xF;
        scratch->pixels[1] = scratch->word & 0xF;
        scratch->out_words[0] |= catalog_glyph_blend_table[scratch->pixels[0] * 3 + scratch->pixels[1]] << 12;
        scratch->pixels[2] = scratch->word >> 12;
        scratch->out_words[1] |= catalog_glyph_blend_table[(scratch->pixels[1] + scratch->pixels[2]) * 2];
        scratch->pixels[3] = (scratch->word >> 8) & 0xF;
        scratch->out_words[1] |= catalog_glyph_blend_table[scratch->pixels[3] * 3 + scratch->pixels[2]] << 4;

        scratch->word = *scratch->cell_words++;
        scratch->pixels[0] = (scratch->word >> 4) & 0xF;
        scratch->pixels[1] = scratch->word & 0xF;
        scratch->out_words[1] |= catalog_glyph_blend_table[scratch->pixels[0] * 3 + scratch->pixels[1]] << 8;
        scratch->pixels[2] = scratch->word >> 12;
        scratch->out_words[1] |= catalog_glyph_blend_table[(scratch->pixels[1] + scratch->pixels[2]) * 2] << 12;
        scratch->pixels[3] = (scratch->word >> 8) & 0xF;
        scratch->out_words[2] |= catalog_glyph_blend_table[scratch->pixels[3] * 3 + scratch->pixels[2]];

        scratch->word = *scratch->cell_words++;
        scratch->pixels[0] = (scratch->word >> 4) & 0xF;
        scratch->pixels[1] = scratch->word & 0xF;
        scratch->out_words[2] |= catalog_glyph_blend_table[scratch->pixels[0] * 3 + scratch->pixels[1]] << 4;
        scratch->pixels[2] = scratch->word >> 12;
        scratch->out_words[2] |= catalog_glyph_blend_table[(scratch->pixels[1] + scratch->pixels[2]) * 2] << 8;
        scratch->pixels[3] = (scratch->word >> 8) & 0xF;
        scratch->out_words[2] &= 0xFFF;

        for (col = 0; col < 3; col++) {
            *scratch->out++ = scratch->out_words[col];
        }
    }

    scratch->out -= 3;
    for (row = 0; row < 3; row++) {
        *scratch->out++ = 0;
    }
    scratch->out = destination;
    return destination;
}
