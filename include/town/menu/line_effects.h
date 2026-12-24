#ifndef TOWN_MENU_LINE_EFFECTS_H
#define TOWN_MENU_LINE_EFFECTS_H
struct ObjectPosition;
struct DoorTransitionEffect;

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgte_matrix.h"

/* Both line builders write an RGB word followed by unsigned screen halves.
 * SetLineG4 uses four vertices and a trailing termination word (0x28 bytes);
 * SetLineG2 uses two vertices (0x14 bytes). */
typedef struct MenuLineVertex {
    SpriteColor color;
    u16 x;
    u16 y;
} MenuLineVertex;

typedef struct MenuLineG4 {
    u32 tag;
    MenuLineVertex vertices[4];
    u32 end;
} MenuLineG4;

typedef struct MenuLineG2 {
    u32 tag;
    MenuLineVertex vertices[2];
} MenuLineG2;

/* Shared scratchpad layout used by the two menu line builders. */
typedef struct MenuLineScratch {
    u8 pad_00[0x24];
    u32 *ordering_table;
    u8 pad_28[0x4C];
    SVECTOR vertices[4];
    s32 interp;
    s32 flag;
    u8 pad_9C[0x28];
    s32 depth;
    u8 pad_C8[0x20];
    /* UNION: draw_random_colored_line and draw_random_tinted_quad_pair pass screen.words as the
     * RotTransPers/RotTransPers4 screen-coordinate outputs and then read the x and y halves of the same
     * scratch words into the packet vertices. */
    union { u16 halves[4][2]; s32 words[4]; } screen;
} MenuLineScratch;

void draw_random_colored_line(Fixed1616 end_point[3], Fixed1616 start_point[3]);
/* Copies the integer halves of a 16.16 position into a vertex for the GTE projection. */
void copy_moving_position_to_menu_point(SVECTOR *dst, Fixed1616 position[3]);

#endif
