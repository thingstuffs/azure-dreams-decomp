#ifndef INCLUDE_SLUS_DISPLAY_COMMANDS_H
#define INCLUDE_SLUS_DISPLAY_COMMANDS_H

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_part_command.h"

/* Display-command lists: 12-byte commands read in order by draw_tinted_node_sprites, which draws the textured quads
 * (codes 0x2C to 0x2F) itself and hands the other commands to build_tinted_command_packet, until a command with flag 0x80 in
 * its first byte ends the list.  The opcode byte is a GPU primitive code (enum GpuPacketCode) or one of the codes
 * below.  A shaded command is followed by one 12-byte slot of extra vertex colours. */
enum DisplayCommandCode {
    DISPLAY_TEXTURE_WINDOW = 0x80,
    DISPLAY_DRAW_MODE = 0x81,
    DISPLAY_ELLIPSE = 0xA0,       /* fan of triangles; GPU_CODE_SEMI_TRANS counts for its triangles */
    DISPLAY_SHADED_ELLIPSE = 0xB0 /* the same with a second colour at the rim */
};

/* The first byte of every display command. */
enum DisplayCommandFlags {
    DISPLAY_MIRROR_X = 0x1,
    DISPLAY_MIRROR_Y = 0x2,
    /* Reverse the quad's winding and invert its facing test. The glyph setup helper also negates X offsets for this
     * flag. */
    DISPLAY_REVERSE_WINDING = 0x4,
    DISPLAY_FACING_TEST = 0x8,     /* the quad is left out when its back is seen; not tested on a command with DISPLAY_LAST */
    DISPLAY_32_SEGMENTS = 0x10,    /* this and the next two only in ellipses: 32 or 64 segments in place of 16 */
    DISPLAY_64_SEGMENTS = 0x20,
    DISPLAY_QUARTER_ELLIPSE = 0x40,
    DISPLAY_LAST = 0x80            /* the list ends here */
};

/* Each command starts with flags and a code. Both renderers use the common geometry fields for quads. The tinted
 * renderer skips projection when the third word is zero. Other fields depend on the command. */
typedef struct DisplayCommand {
    /* 0x00 */ u8 flags;  /* enum DisplayCommandFlags */
    /* 0x01 */ u8 code;   /* GPU primitive code (0x28, 0x2C, 0x38, 0x3C, 0x48), or 0x80 plus an escape */
    /* 0x02 */ s8 x;      /* left edge, relative to the node position */
    /* 0x03 */ s8 y;      /* top edge, relative to the node position */
    /* 0x04 */ struct { u16 tpage, clut; u8 u0, v0; } texture; /* of a textured quad (0x2C, 0x2E) */
    /* 0x0A */ u8 width;
    /* 0x0B */ u8 height;
} DisplayCommand;

/* Flat quad (0x28), shaded quad (0x38) and three-point line (0x48): the colour of the first corner.  A
 * shaded command is followed by one PacketColorWords slot with the other three corners' colours. */
typedef struct ColorCommand {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 code;
    /* 0x02 */ s8 x;
    /* 0x03 */ s8 y;
    /* 0x04 */ s32 color;
    /* 0x08 */ u8 pad_08[2];
    /* 0x0A */ u8 width;
    /* 0x0B */ u8 height;
} ColorCommand;


/* Shaded ellipse fan (opcode 0xB0 | 2); build_elliptical_triangle_fan expands it.  The first word of the colour slot
 * after it is the packed RGB of the rim. */
typedef struct EllipseFanCommand {
    /* 0x00 */ u8 flags;        /* enum DisplayCommandFlags */
    /* 0x01 */ u8 opcode;
    /* 0x02 */ s8 x;            /* left edge, relative to the node position */
    /* 0x03 */ s8 y;            /* top edge, relative to the node position */
    /* 0x04 */ s32 center_color; /* packed RGB of the fan centre */
    /* 0x08 */ s32 extent;      /* Signed X and Y centre offsets followed by unsigned width and height, one byte
                                 * each. A zero projected radius on either axis suppresses the fan. */
} EllipseFanCommand;

/* Draw-mode command (opcode 0x81): SetDrawMode with drawing to the display area allowed. */
typedef struct DrawModeCommand {
    /* 0x00 */ u8 flags;        /* 0x80 last command */
    /* 0x01 */ u8 opcode;
    /* 0x02 */ u8 pad_02[2];
    /* 0x04 */ u16 tpage;       /* texture page and blend-mode bits */
    /* 0x06 */ u16 dither;      /* nonzero dithers */
    /* 0x08 */ u8 pad_08[4];
} DrawModeCommand;

/* The 0x80 display command encodes the texture window size minus one. */
typedef struct TextureWindowCommand {
    u8 flags;
    u8 code;
    u8 pad_02[6];
    u8 x;
    u8 y;
    u8 width_minus_one;
    u8 height_minus_one;
} TextureWindowCommand;

/* One 12-byte slot of a command list.
 * UNION: the code byte, which every kind has at the same place, selects the member: build_tinted_command_packet tests it and reads
 * part of a shaded textured quad, color of a flat or shaded quad or a line, fan of an ellipse, mode of a draw mode and
 * window of a texture window. The slot after a shaded command has no code of its own: the command before it says that it
 * holds colors. build_tinted_gradient_rect writes quads, colours and a draw mode slot by slot, card_background_init_prims a
 * fan, its colours and a draw mode, the text builders part (a glyph or an icon), init_tpage_prims and
 * card_background_build_draw_packets two windows, a part and a draw mode.
 * common is the frame every kind begins with, and the texture of a textured quad: for that kind common and part have the
 * same members, and the drawing routines read as common.texture what the text builders wrote as part. words is the slot
 * as draw_tinted_node_sprites copies it, whatever its kind. It places no corners when words[2] is zero. */
typedef union CommandSlot {
    DisplayCommand common;
    u32 words[3];
    ColorCommand color;
    EllipseFanCommand fan;
    DrawModeCommand mode;
    TextureWindowCommand window;
    SpritePartTexture part;
    PacketColorWords colors;
} CommandSlot;

/* An address in the list that transform_linked_quad_batches draws (QuadBatch.commands) may stand there without its top
 * bit. When a floating number widget has faded out, update_floating_number_widget_fade calls noop_release_notification, an
 * empty routine in this game, for the slots marked so. create_pulsing_effect_object marks its text too, but nothing reads the
 * mark there. The drawer puts the bit back on its own copy, never in the list. */
#define COMMAND_SLOT_WITH_NOTICE(slot) ((CommandSlot *)((unsigned long)(slot) & 0x7FFFFFFF))
#define COMMAND_SLOT_HAS_NOTICE(slot) ((s32)(slot) > 0)
#define COMMAND_SLOT_ADDRESS(slot) ((CommandSlot *)((unsigned long)(slot) | 0x80000000))

/* Shaded quad (0x38, 0x3A semi-transparent): the command carries the first corner's colour, the slot
 * after it the other three corners' colours. */
typedef struct ShadedQuadCommand {
    /* 0x00 */ ColorCommand command;
    /* 0x0C */ PacketColorWords colors;
} ShadedQuadCommand;

/* Panel of two colors behind a town shop or a dungeon menu (build_panel_rectangle_packets): a draw mode, the left
 * and right halves of the rectangle as shaded quads with swapped colors, and the draw mode that ends the list. */
typedef struct PanelRectangleCommands {
    CommandSlot slots[6];
} PanelRectangleCommands;

/* PanelRectangleCommands.slots ends with a draw mode after two shaded halves. */
enum PanelRectangleSlot {
    /* The closing draw mode restores dithering and takes DISPLAY_LAST on a standalone panel */
    PANEL_RECT_END_MODE_SLOT = 5,
};

/* Tinted gradient rectangle (build_tinted_gradient_rect): a shaded top band and its colours, a flat middle band, a
 * shaded bottom band and its colours, and the draw mode that ends the list. */
typedef struct GradientRectCommands {
    CommandSlot slots[6];
} GradientRectCommands;

/* A rectangle's two outline lines, then its gradient fill (init_packet_pair_and_gradient, init_panel_prims). */
typedef struct OutlinedGradientCommands {
    /* 0x00 */ ColorCommand outline[2];
    /* 0x18 */ GradientRectCommands fill;
} OutlinedGradientCommands;

/* A semi-transparent flat quad (0x2A) and the draw mode that ends the list
 * (initialize_shop_display_records). */
typedef struct FlatQuadCommands {
    CommandSlot slots[2];
} FlatQuadCommands;

/* The shop window's header panel: the two-colour panel, then the translucent quad list. */
typedef struct ShopPanelCommands {
    /* 0x00 */ PanelRectangleCommands frame;
    /* 0x48 */ FlatQuadCommands shade;
} ShopPanelCommands;

/* CommandSlot stride of a shaded display command. */
enum DisplayCommandSize {
    DISPLAY_SHADED_SLOTS = 2, /* Step over the command and the following slot of additional vertex colors */
};

/* The backdrop quad uses this VRAM row for its color table. */
enum BackdropPalette {
    BACKDROP_CLUT_ROW = 0x1F5, /* Read the eight-bit backdrop palette at x zero on this row */
};

/* Display command opcodes use the high bit for extended commands. */
enum DisplayOpcodeMask {
    DISPLAY_OPCODE_MASK = 0x7F, /* Strip the extension bit while retaining the GPU option bits */
};

#endif
