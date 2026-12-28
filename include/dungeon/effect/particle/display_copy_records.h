#ifndef DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H
#define DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H

#include "common.h"

/* One rectangle of video memory in the eight-entry texture tables of the display effects. */
typedef struct {
    u16 x;
    u16 y;
    s16 w;
    s16 h;
} Rect16;

typedef struct {
    Rect16 rect[8];
} RectTable;

typedef struct {
    u32 word[3];
} __attribute__((packed)) PackedVec3;

typedef Rect16 Rect __attribute__((aligned(1)));

/* A particle's 12-byte sprite command template, copied unaligned; the bytes named width and height are its texture
 * corner (u0, v0), which some copies overwrite. */
typedef struct PackedResource { u8 command_header[8], u0, v0, texture_extents[2]; } __attribute__((packed)) PackedResource;

typedef struct PaletteControl {
    u8 ellipse_shape[0x10];
    u8 center_r, center_g, center_b, reserved_13;
    u8 outer_r, outer_g, outer_b;
} PaletteControl;

extern PackedResource linked_particle_resource_template;
extern PackedResource linked_particle_alt_resource_template;
extern PaletteControl transition_ellipse_parameters;

#endif
