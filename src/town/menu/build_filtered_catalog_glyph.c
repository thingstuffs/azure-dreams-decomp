#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog.h"
#include "town/data.h"
#include "sdk/libapi.h"

typedef struct {
    /* 0x000 */ u8 *p0;
    /* 0x004 */ u8 *p1;
    /* 0x008 */ u16 *p2;
    /* 0x00C */ u16 *src;
    /* 0x010 */ s16 *out;
    /* 0x014 */ u8 n[8];
    /* 0x01C */ u8 pad1C[0x34 - 0x1C];
    /* 0x034 */ u8 grid[180];
    /* 0x0E8 */ u8 cell[128];
    /* 0x168 */ u16 o[3];
    /* 0x16E */ u16 pad16E;
    /* 0x170 */ u16 word;
    /* 0x172 */ u16 first;
    /* 0x174 */ u16 second;
    /* 0x176 */ u8 mask;
    /* 0x177 */ u8 cnt;
} FilteredGlyphScratch;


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
    scratch->src = (u16 *)glyph_addr;
    if (glyph_addr == -1) {
        return 0;
    }
    if (glyph_code == 0x81F1) {
        scratch->src = catalog_override_glyph;
    }

    scratch->p0 = (u8 *)0x1F800034;
    for (row = 0; row < 180; row++) {
        *scratch->p0++ = 0;
    }

    scratch->p0 = &scratch->grid[10];
    for (row = 0; row < 15; row++) {
        scratch->word = *scratch->src++;
        for (col = 0; col < 8; col++) {
            scratch->n[col] = 0;
        }
        for (col = 1; col >= 0; col--) {
            pixel_pair_0 = scratch->n[0];
            if ((scratch->word >> (col + 6)) & 1)
                pixel_pair_0 |= 1 << (col * 4);
            scratch->n[0] = pixel_pair_0;
            pixel_pair_1 = scratch->n[1];
            if ((scratch->word >> (col + 4)) & 1)
                pixel_pair_1 |= 1 << (col * 4);
            scratch->n[1] = pixel_pair_1;
            pixel_pair_2 = scratch->n[2];
            if ((scratch->word >> (col + 2)) & 1)
                pixel_pair_2 |= 1 << (col * 4);
            scratch->n[2] = pixel_pair_2;
            pixel_pair_3 = scratch->n[3];
            if ((scratch->word >> col) & 1)
                pixel_pair_3 |= 1 << (col * 4);
            scratch->n[3] = pixel_pair_3;
            pixel_pair_4 = scratch->n[4];
            if ((scratch->word >> (col + 14)) & 1)
                pixel_pair_4 |= 1 << (col * 4);
            scratch->n[4] = pixel_pair_4;
            pixel_pair_5 = scratch->n[5];
            if ((scratch->word >> (col + 12)) & 1)
                pixel_pair_5 |= 1 << (col * 4);
            scratch->n[5] = pixel_pair_5;
            pixel_pair_6 = scratch->n[6];
            if ((scratch->word >> (col + 10)) & 1)
                pixel_pair_6 |= 1 << (col * 4);
            scratch->n[6] = pixel_pair_6;
            pixel_pair_7 = scratch->n[7];
            if ((scratch->word >> (col + 8)) & 1)
                pixel_pair_7 |= 1 << (col * 4);
            scratch->n[7] = pixel_pair_7;
        }
        *scratch->p0++ = 0;
        for (col = 0; col < 8; col++) {
            *scratch->p0++ = scratch->n[col];
        }
        *scratch->p0++ = 0;
    }

    scratch->p1 = scratch->cell;
    for (row = 1; row < 17; row++) {
        for (col = 1; col < 9; col++) {
            *scratch->p1++ = scratch->grid[row * 10 + col];
        }
    }

    scratch->p1 = scratch->cell;
    for (row = 1; row < 17; row++) {
        for (col = 1; col < 9; col++) {
            scratch->p0 = &scratch->grid[row * 10 + col];

            if (scratch->p0[0] & 0xF0) {
                scratch->mask = 0;
                scratch->cnt = 0;
                if (scratch->p0[-11] & 0x0F) {
                    scratch->mask |= 0x80;
                    scratch->cnt++;
                }
                if (scratch->p0[-10] & 0xF0) {
                    scratch->mask |= 0x40;
                    scratch->cnt++;
                }
                if (scratch->p0[-10] & 0x0F) {
                    scratch->mask |= 0x20;
                    scratch->cnt++;
                }
                if (scratch->p0[-1] & 0x0F) {
                    scratch->mask |= 0x01;
                    scratch->cnt++;
                }
                if (scratch->p0[0] & 0x0F) {
                    scratch->mask |= 0x10;
                    scratch->cnt++;
                }
                if (scratch->p0[9] & 0x0F) {
                    scratch->mask |= 0x02;
                    scratch->cnt++;
                }
                if (scratch->p0[10] & 0xF0) {
                    scratch->mask |= 0x04;
                    scratch->cnt++;
                }
                if (scratch->p0[10] & 0x0F) {
                    scratch->mask |= 0x08;
                    scratch->cnt++;
                }

                switch (scratch->cnt) {
                case 0:
                    scratch->p1[0] = (scratch->p1[0] & 0x0F) | 0x20;
                    break;
                case 1:
                    scratch->p1[0] = (scratch->p1[0] & 0x0F) | 0x20;
                    switch (scratch->mask) {
                    case 0x80:
                        scratch->p1[-9] = (scratch->p1[-9] & 0xF0) | 2;
                        break;
                    case 0x40:
                        scratch->p1[-8] = (scratch->p1[-8] & 0x0F) | 0x20;
                        break;
                    case 0x20:
                        scratch->p1[-8] = (scratch->p1[-8] & 0xF0) | 2;
                        break;
                    case 0x01:
                        scratch->p1[-1] = (scratch->p1[-1] & 0xF0) | 2;
                        break;
                    case 0x10:
                        scratch->p1[0] = (scratch->p1[0] & 0xF0) | 2;
                        break;
                    case 0x02:
                        scratch->p1[7] = (scratch->p1[7] & 0xF0) | 2;
                        break;
                    case 0x04:
                        scratch->p1[8] = (scratch->p1[8] & 0x0F) | 0x20;
                        break;
                    case 0x08:
                        scratch->p1[8] = (scratch->p1[8] & 0xF0) | 2;
                        break;
                    }
                    break;
                case 2:
                    for (neighbor_bit = 0; neighbor_bit < 7; neighbor_bit++) {
                        if ((scratch->mask >> neighbor_bit) & 1)
                            break;
                    }
                    scratch->first = neighbor_bit++;
                    for (; neighbor_bit < 8; neighbor_bit++) {
                        if ((scratch->mask >> neighbor_bit) & 1)
                            break;
                    }
                    scratch->second = neighbor_bit;
                    gap_offset = neighbor_bit - scratch->first - 3;
                    if (gap_offset < 3)
                        break;

                    scratch->p1[0] = (scratch->p1[0] & 0x0F) | 0x20;
                    for (neighbor_bit = 0; neighbor_bit < 8; neighbor_bit++) {
                        if ((scratch->mask >> neighbor_bit) & 1) {
                            switch (neighbor_bit) {
                            case 7:
                                scratch->p1[-9] = (scratch->p1[-9] & 0xF0) | 2;
                                break;
                            case 6:
                                scratch->p1[-8] = (scratch->p1[-8] & 0x0F) | 0x20;
                                break;
                            case 5:
                                scratch->p1[-8] = (scratch->p1[-8] & 0xF0) | 2;
                                break;
                            case 0:
                                scratch->p1[-1] = (scratch->p1[-1] & 0xF0) | 2;
                                break;
                            case 4:
                                scratch->p1[0] = (scratch->p1[0] & 0xF0) | 2;
                                break;
                            case 1:
                                scratch->p1[7] = (scratch->p1[7] & 0xF0) | 2;
                                break;
                            case 2:
                                scratch->p1[8] = (scratch->p1[8] & 0x0F) | 0x20;
                                break;
                            case 3:
                                scratch->p1[8] = (scratch->p1[8] & 0xF0) | 2;
                                break;
                            }
                        }
                    }
                    break;
                default:
                    break;
                }
            }

            if (scratch->p0[0] & 0x0F) {
                scratch->mask = 0;
                scratch->cnt = 0;
                if (scratch->p0[-10] & 0xF0) {
                    scratch->mask |= 0x80;
                    scratch->cnt++;
                }
                if (scratch->p0[-10] & 0x0F) {
                    scratch->mask |= 0x40;
                    scratch->cnt++;
                }
                if (scratch->p0[-9] & 0xF0) {
                    scratch->mask |= 0x20;
                    scratch->cnt++;
                }
                if (scratch->p0[0] & 0xF0) {
                    scratch->mask |= 0x01;
                    scratch->cnt++;
                }
                if (scratch->p0[1] & 0xF0) {
                    scratch->mask |= 0x10;
                    scratch->cnt++;
                }
                if (scratch->p0[10] & 0xF0) {
                    scratch->mask |= 0x02;
                    scratch->cnt++;
                }
                if (scratch->p0[10] & 0x0F) {
                    scratch->mask |= 0x04;
                    scratch->cnt++;
                }
                if (scratch->p0[11] & 0xF0) {
                    scratch->mask |= 0x08;
                    scratch->cnt++;
                }

                switch (scratch->cnt) {
                case 0:
                    scratch->p1[0] = (scratch->p1[0] & 0xF0) | 2;
                    break;
                case 1:
                    scratch->p1[0] = (scratch->p1[0] & 0xF0) | 2;
                    switch (scratch->mask) {
                    case 0x80:
                        scratch->p1[-8] = (scratch->p1[-8] & 0x0F) | 0x20;
                        break;
                    case 0x40:
                        scratch->p1[-8] = (scratch->p1[-8] & 0xF0) | 2;
                        break;
                    case 0x20:
                        scratch->p1[-7] = (scratch->p1[-7] & 0x0F) | 0x20;
                        break;
                    case 0x01:
                        scratch->p1[0] = (scratch->p1[0] & 0x0F) | 0x20;
                        break;
                    case 0x10:
                        scratch->p1[1] = (scratch->p1[1] & 0x0F) | 0x20;
                        break;
                    case 0x02:
                        scratch->p1[8] = (scratch->p1[8] & 0x0F) | 0x20;
                        break;
                    case 0x04:
                        scratch->p1[8] = (scratch->p1[8] & 0xF0) | 2;
                        break;
                    case 0x08:
                        scratch->p1[9] = (scratch->p1[9] & 0x0F) | 0x20;
                        break;
                    }
                    break;
                case 2:
                    for (neighbor_bit = 0; neighbor_bit < 7; neighbor_bit++) {
                        if ((scratch->mask >> neighbor_bit) & 1)
                            break;
                    }
                    scratch->first = neighbor_bit++;
                    for (; neighbor_bit < 8; neighbor_bit++) {
                        if ((scratch->mask >> neighbor_bit) & 1)
                            break;
                    }
                    scratch->second = neighbor_bit;
                    gap_offset = neighbor_bit - scratch->first - 3;
                    if (gap_offset < 3)
                        break;

                    scratch->p1[0] = (scratch->p1[0] & 0xF0) | 2;
                    for (neighbor_bit = 0; neighbor_bit < 8; neighbor_bit++) {
                        if ((scratch->mask >> neighbor_bit) & 1) {
                            switch (neighbor_bit) {
                            case 7:
                                scratch->p1[-8] = (scratch->p1[-8] & 0x0F) | 0x20;
                                break;
                            case 6:
                                scratch->p1[-8] = (scratch->p1[-8] & 0xF0) | 2;
                                break;
                            case 5:
                                scratch->p1[-7] = (scratch->p1[-7] & 0x0F) | 0x20;
                                break;
                            case 0:
                                scratch->p1[0] = (scratch->p1[0] & 0x0F) | 0x20;
                                break;
                            case 4:
                                scratch->p1[1] = (scratch->p1[1] & 0x0F) | 0x20;
                                break;
                            case 1:
                                scratch->p1[8] = (scratch->p1[8] & 0x0F) | 0x20;
                                break;
                            case 2:
                                scratch->p1[8] = (scratch->p1[8] & 0xF0) | 2;
                                break;
                            case 3:
                                scratch->p1[9] = (scratch->p1[9] & 0x0F) | 0x20;
                                break;
                            }
                        }
                    }
                    break;
                default:
                    break;
                }
            }

            scratch->p1++;
        }
    }

    scratch->p2 = (u16 *)scratch->cell;
    scratch->out = destination;
    for (row = 0; row < 16; row++) {
        for (col = 0; col < 3; col++) {
            scratch->o[col] = 0;
        }

        scratch->word = *scratch->p2++;
        scratch->n[0] = (scratch->word >> 4) & 0xF;
        scratch->n[1] = scratch->word & 0xF;
        scratch->o[0] |= catalog_glyph_blend_table[scratch->n[0] * 3 + scratch->n[1]];
        scratch->n[2] = scratch->word >> 12;
        scratch->o[0] |= catalog_glyph_blend_table[(scratch->n[1] + scratch->n[2]) * 2] << 4;
        scratch->n[3] = (scratch->word >> 8) & 0xF;
        scratch->o[0] |= catalog_glyph_blend_table[scratch->n[3] * 3 + scratch->n[2]] << 8;

        scratch->word = *scratch->p2++;
        scratch->n[0] = (scratch->word >> 4) & 0xF;
        scratch->n[1] = scratch->word & 0xF;
        scratch->o[0] |= catalog_glyph_blend_table[scratch->n[0] * 3 + scratch->n[1]] << 12;
        scratch->n[2] = scratch->word >> 12;
        scratch->o[1] |= catalog_glyph_blend_table[(scratch->n[1] + scratch->n[2]) * 2];
        scratch->n[3] = (scratch->word >> 8) & 0xF;
        scratch->o[1] |= catalog_glyph_blend_table[scratch->n[3] * 3 + scratch->n[2]] << 4;

        scratch->word = *scratch->p2++;
        scratch->n[0] = (scratch->word >> 4) & 0xF;
        scratch->n[1] = scratch->word & 0xF;
        scratch->o[1] |= catalog_glyph_blend_table[scratch->n[0] * 3 + scratch->n[1]] << 8;
        scratch->n[2] = scratch->word >> 12;
        scratch->o[1] |= catalog_glyph_blend_table[(scratch->n[1] + scratch->n[2]) * 2] << 12;
        scratch->n[3] = (scratch->word >> 8) & 0xF;
        scratch->o[2] |= catalog_glyph_blend_table[scratch->n[3] * 3 + scratch->n[2]];

        scratch->word = *scratch->p2++;
        scratch->n[0] = (scratch->word >> 4) & 0xF;
        scratch->n[1] = scratch->word & 0xF;
        scratch->o[2] |= catalog_glyph_blend_table[scratch->n[0] * 3 + scratch->n[1]] << 4;
        scratch->n[2] = scratch->word >> 12;
        scratch->o[2] |= catalog_glyph_blend_table[(scratch->n[1] + scratch->n[2]) * 2] << 8;
        scratch->n[3] = (scratch->word >> 8) & 0xF;
        scratch->o[2] &= 0xFFF;

        for (col = 0; col < 3; col++) {
            *scratch->out++ = scratch->o[col];
        }
    }

    scratch->out -= 3;
    for (row = 0; row < 3; row++) {
        *scratch->out++ = 0;
    }
    scratch->out = destination;
    return destination;
}
