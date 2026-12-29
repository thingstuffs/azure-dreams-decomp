#ifndef SDK_GPU_CODES_H
#define SDK_GPU_CODES_H

/* The command byte of a drawing packet, as the graphics chip reads it. */
enum GpuPacketCode {
    GPU_POLY_F3 = 0x20,  /* F one colour, G one colour per corner, T with a texture; 3 or 4 corners */
    GPU_POLY_F4 = 0x28,
    GPU_POLY_FT4 = 0x2C,
    GPU_POLY_G3 = 0x30,
    GPU_POLY_GT3 = 0x34,
    GPU_POLY_G4 = 0x38,
    GPU_POLY_GT4 = 0x3C,
    GPU_LINE_F2 = 0x40, /* lines through 2 or 3 points */
    GPU_LINE_F3 = 0x48,
    GPU_LINE_G2 = 0x50,
    GPU_LINE_G3 = 0x58,
    GPU_TILE = 0x60,   /* a filled rectangle of any size */
    GPU_TILE_1 = 0x68 /* one pixel */
};

/* The first word after the tag: the colour, blue above green above red, and the code. */
#define GPU_COLOR_WORD(code, color) ((code) << 24 | (color))

#define GPU_LINE_END 0x55555555 /* the word after the last point of a line through 3 points or more */

/* The length of a packet for setlen: its words after the tag. */
enum GpuPacketLength {
    GPU_DRAW_TPAGE_LENGTH = 1,
    GPU_TILE_1_LENGTH = 2,
    GPU_TILE_LENGTH = 3,
    GPU_POLY_F3_LENGTH = 4,
    GPU_POLY_F4_LENGTH = 5,
    GPU_POLY_G3_LENGTH = 6,
    GPU_POLY_G4_LENGTH = 8,
    GPU_POLY_FT4_LENGTH = 9,
    GPU_POLY_GT3_LENGTH = 9,
    GPU_POLY_GT4_LENGTH = 12,
    GPU_LINE_F2_LENGTH = 3,
    GPU_LINE_G2_LENGTH = 4,
    GPU_LINE_F3_LENGTH = 5,
    GPU_LINE_G3_LENGTH = 7
};

/* Bits that every one of them can have. */
#define GPU_CODE_RAW_TEXTURE 0x1 /* the texture is drawn as it is, the colour of the packet does not shade it */
#define GPU_CODE_SEMI_TRANS 0x2  /* drawn semi-transparent, blended as the texture page says */
/* Clear the blending bit of the command byte while preserving all other bits */
#define GPU_CODE_CLEAR_SEMI_TRANS 0xFD

/* The first two arguments of GetTPage. The blend rate is also bits 5 and 6 of the texture page (BLEND_ADD and the others
 * in shared/sprite_frame_state.h) and counts only for packets with GPU_CODE_SEMI_TRANS. */
enum TextureDepth {
    TEXTURE_4BIT = 0, /* with a palette of 16 colours */
    TEXTURE_8BIT = 1, /* with a palette of 256 colours */
    TEXTURE_16BIT = 2 /* without a palette */
};
enum BlendRate {
    BLEND_RATE_HALF = 0,       /* background / 2 + sprite / 2 */
    BLEND_RATE_ADD = 1,        /* background + sprite */
    CYLINDER_OPAQUE = 4, /* Draw the cylinder without setting the semi-transparency bit */
    BLEND_RATE_SUBTRACT = 2,   /* background - sprite */
    BLEND_RATE_ADD_QUARTER = 3 /* background + sprite / 4 */
};

/* Packed RGB argument of GPU_COLOR_WORD. */
enum GpuRgb {
    /* No color of its own; a translucent black shape darkens the background or leaves it as it is */
    GPU_RGB_BLACK = 0,
};

/* The GPU command byte holds the primitive type above its two option bits. */
enum GpuPrimitiveMask {
    GPU_PRIMITIVE_MASK = 0xFC, /* Ignore raw texture and transparency options when identifying a primitive */
};

/* The high bit of a 16-bit palette colour controls textured semi-transparency. */
enum PaletteColorFlag {
    PALETTE_STP_BIT = 0x8000, /* Allow this texel to blend when the primitive requests semi-transparency */
};

#endif
