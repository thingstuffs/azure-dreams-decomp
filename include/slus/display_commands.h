#ifndef INCLUDE_SLUS_DISPLAY_COMMANDS_H
#define INCLUDE_SLUS_DISPLAY_COMMANDS_H

#include "common.h"
#include "shared/gpu_packets.h"

/* Display-command lists: 12-byte commands read in order by draw_tinted_node_sprites, which hands each
 * one to apply_command_colors until a command with flag 0x80 in its first byte ends the list.  The
 * opcode byte is a GPU primitive code (0x28 flat quad, 0x38 shaded quad, 0x2C textured quad), or 0x80
 * plus an escape: 0x80 texture window, 0x81 draw mode, 0xA0/0xB0 flat/shaded ellipse fan (bit 2 is the
 * GPU semi-transparency bit of the emitted triangles).  A shaded command is followed by one 12-byte
 * slot of extra vertex colours. */

/* Every display command is twelve bytes and begins with the same frame.  draw_tinted_node_sprites and
 * transform_linked_quad_batches place every kind from x/y and width/height before they dispatch on the
 * code; the bytes between hold the kind's own data (the records below). */
typedef struct DisplayCommand {
    /* 0x00 */ u8 flags;  /* 0x80 last command; 1 / 2 mirror x / y; the batch walker also reads 4 (reverse winding) and 8 (facing test) */
    /* 0x01 */ u8 code;   /* GPU primitive code (0x28, 0x2C, 0x38, 0x3C, 0x48), or 0x80 plus an escape */
    /* 0x02 */ s8 x;      /* left edge, relative to the node position */
    /* 0x03 */ s8 y;      /* top edge, relative to the node position */
    /* 0x04 */ u8 pad_04[6];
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


/* Shaded ellipse fan (opcode 0xB0 | 2) with its colour slot; build_elliptical_triangle_fan expands it. */
typedef struct EllipseFanCommand {
    /* 0x00 */ u8 flags;        /* 0x80 last command; 0x40 quarter ellipse; 0x20 / 0x10 64 / 32 segments; 1 / 2 mirror x / y */
    /* 0x01 */ u8 opcode;
    /* 0x02 */ s8 x;            /* left edge, relative to the node position */
    /* 0x03 */ s8 y;            /* top edge, relative to the node position */
    /* 0x04 */ s32 center_color; /* packed RGB of the fan centre */
    /* 0x08 */ s32 extent;      /* s8 centre offset x / y, then u8 width / height; zero draws nothing */
    /* 0x0C */ s32 edge_color;  /* packed RGB of the rim (first word of the colour slot) */
    /* 0x10 */ u8 pad_10[8];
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

/* Shaded quad (0x38, 0x3A semi-transparent): the command carries the first corner's colour, the slot
 * after it the other three corners' colours. */
typedef struct ShadedQuadCommand {
    /* 0x00 */ ColorCommand command;
    /* 0x0C */ PacketColorWords colors;
} ShadedQuadCommand;

/* Two-colour panel (build_panel_rectangle_packets): a draw mode, the left and right halves of the
 * rectangle as shaded quads with swapped colours, and the draw mode that ends the list. */
typedef struct PanelRectangleCommands {
    /* 0x00 */ DrawModeCommand begin;
    /* 0x0C */ ShadedQuadCommand left;
    /* 0x24 */ ShadedQuadCommand right;
    /* 0x3C */ DrawModeCommand end;
} PanelRectangleCommands;

/* Tinted gradient rectangle (build_tinted_gradient_rect): a shaded top band, a flat middle band, a
 * shaded bottom band and the draw mode that ends the list. */
typedef struct GradientRectCommands {
    /* 0x00 */ ShadedQuadCommand top;
    /* 0x18 */ ColorCommand middle;
    /* 0x24 */ ShadedQuadCommand bottom;
    /* 0x3C */ DrawModeCommand end;
} GradientRectCommands;

/* A rectangle's two outline lines, then its gradient fill (init_packet_pair_and_gradient, init_panel_prims). */
typedef struct OutlinedGradientCommands {
    /* 0x00 */ ColorCommand outline[2];
    /* 0x18 */ GradientRectCommands fill;
} OutlinedGradientCommands;

/* A semi-transparent flat quad (0x2A) and the draw mode that ends the list
 * (initialize_shop_display_records). */
typedef struct FlatQuadCommands {
    /* 0x00 */ ColorCommand quad;
    /* 0x0C */ DrawModeCommand end;
} FlatQuadCommands;

/* The shop window's header panel: the two-colour panel, then the translucent quad list. */
typedef struct ShopPanelCommands {
    /* 0x00 */ PanelRectangleCommands frame;
    /* 0x48 */ FlatQuadCommands shade;
} ShopPanelCommands;

/* Menu-backdrop glow list: one shaded ellipse fan, then the draw mode that ends the list. */
typedef struct EllipseGlowCommands {
    /* 0x00 */ EllipseFanCommand fan;
    /* 0x18 */ DrawModeCommand draw_mode;
} EllipseGlowCommands;

/* A backdrop reserves 0x78 bytes for each of its three glow lists. */
typedef struct EllipseGlowBuffer {
    EllipseGlowCommands commands;
    u8 pad_24[0x78 - 0x24];
} EllipseGlowBuffer;

#endif
