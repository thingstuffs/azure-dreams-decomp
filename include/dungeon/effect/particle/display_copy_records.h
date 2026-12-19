#ifndef DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H
#define DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H

#include "common.h"

/* One screen rectangle in the eight-entry texture tables of the display effects. */
typedef struct {
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} Rect16;

typedef struct {
    Rect16 rect[8];
} RectTable;

typedef struct {
    u32 word[3];
} __attribute__((packed)) PackedVec3;

typedef struct {
    u32 word[4];
} __attribute__((packed)) PackedBlock;

typedef struct {
    u32 word[4];
} AlignedBlock;

typedef Rect16 Rect __attribute__((aligned(1)));

extern Rect rotating_rect_effect_clip_rect;
extern Rect reverse_rotating_sprite_clip_rect;

/* A particle's 12-byte sprite command template, copied unaligned; the copy's two size bytes are rewritten. */
typedef struct PackedResource { u8 reserved_00[8], width, height, reserved_0A[2]; } __attribute__((packed)) PackedResource;

typedef struct PaletteControl {
    u8 reserved_00[0x10];
    u8 low_r, low_g, low_b, reserved_13;
    u8 high_r, high_g, high_b;
} PaletteControl;

extern PackedResource linked_particle_resource_template;
extern PackedResource linked_particle_alt_resource_template;
extern PaletteControl ellipse_palette_channel_limits;

#endif
