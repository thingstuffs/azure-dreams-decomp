#ifndef DUNGEON_EFFECT_FLIGHT_LINE_H
#define DUNGEON_EFFECT_FLIGHT_LINE_H

#include "dungeon/effect/projected_quad_scratch.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"

/* The line that a spell draws from its release point while it flies to the target.
 * The timer of the spell counts the 15 ticks of the flight from 1. The eighths and the color steps below
 * hold only for passes of seven ticks. */
enum FlightLineTick {
    FLIGHT_LINE_EXTEND_FIRST = 1,
    FLIGHT_LINE_EXTEND_LAST = 7,
    FLIGHT_LINE_FULL = 8,
    FLIGHT_LINE_RETRACT_FIRST = 9,
    FLIGHT_LINE_RETRACT_LAST = 15
};

/* The velocity is the distance to the target divided by this many ticks. */
enum { FLIGHT_LINE_TICKS = 15 };

enum LineEndpoint { LINE_TAIL = 0, LINE_TIP = 1 };

enum {
    LINE_GRAY = 0x40,
    LINE_VIOLET_RED = 0x7F,
    LINE_VIOLET_BLUE = 0xFF
};

/* The tip and tail each travel from 2/8 to 8/8 of the path. Their colors use the same count. */
static __inline__ s32 line_eighths(enum LineEndpoint moving, s32 ticks)
{
    return moving == LINE_TIP ? ticks + 1 : ticks - FLIGHT_LINE_EXTEND_LAST;
}

/* Scale the signed span in 16.16 so fractional eighths survive the multiplication.
 * A macro, because the inline functions that were tried compile to other code. */
#define ADVANCE_LINE_AXIS(points, moving, axis, ticks, delta) {                                     \
    (delta).w.i = (points)[LINE_TIP].axis - (points)[LINE_TAIL].axis;                               \
    (delta).w.frac = 0;                                                                             \
    (delta).v >>= 3;                                                                                \
    (delta).v *= line_eighths((moving), (ticks));                                                   \
    (points)[moving].axis = (points)[LINE_TAIL].axis + (delta).w.i;                                 \
}

/* Move one end along the original span. The timer expression runs once per axis. */
#define ADVANCE_LINE_ENDPOINT(points, moving, ticks, delta) {                               \
    ADVANCE_LINE_AXIS(points, moving, vx, ticks, delta);                                            \
    ADVANCE_LINE_AXIS(points, moving, vy, ticks, delta);                                            \
    ADVANCE_LINE_AXIS(points, moving, vz, ticks, delta);                                            \
}

static __inline__ void set_gray_tail(LINE_G2 *packet)
{
    packet->r0 = LINE_GRAY;
    packet->g0 = LINE_GRAY;
    packet->b0 = LINE_GRAY;
}

/* The tip stays violet while the tail catches up. */
static __inline__ void set_violet_tip(LINE_G2 *packet, s32 violet_red)
{
    packet->r1 = violet_red;
    packet->g1 = 0;
    packet->b1 = LINE_VIOLET_BLUE;
}

/* Color the moving tip while the tail stays gray. Red, green and blue rise with each eighth. */
static __inline__ void shade_moving_tip(LINE_G2 *packet, s32 ticks)
{
    s32 red_step = 15;
    s32 green_step = 8;
    s32 blue_step = 23;
    s32 eighths = line_eighths(LINE_TIP, ticks);
    s32 red = LINE_GRAY + eighths * red_step;
    s32 blue = LINE_GRAY + eighths * blue_step;
    s32 green = LINE_GRAY - (FLIGHT_LINE_EXTEND_LAST - ticks) * green_step;

    set_gray_tail(packet);
    packet->r1 = red;
    packet->g1 = green;
    packet->b1 = blue;
}

/* Color the moving tail while the tip stays violet. Red and blue rise with each eighth, green falls. */
static __inline__ void shade_moving_tail(LINE_G2 *packet, s32 ticks, s32 violet_red)
{
    s32 red_step = 15;
    s32 green_step = 8;
    s32 blue_step = 23;
    s32 eighths = line_eighths(LINE_TAIL, ticks);
    s32 red = LINE_GRAY + eighths * red_step;
    s32 blue = LINE_GRAY + eighths * blue_step;
    s32 green = (FLIGHT_LINE_RETRACT_LAST - ticks) * green_step;

    set_violet_tip(packet, violet_red);
    packet->r0 = red;
    packet->g0 = green;
    packet->b0 = blue;
}

/* RotTransPers packs screen X and Y into one word and returns a quarter of the screen Z. */
static __inline__ s32 project_line_endpoint(ProjectedQuadScratch *scratch, enum LineEndpoint end)
{
    return RotTransPers(&scratch->vertices[end], &scratch->screen[end].word,
                        &scratch->depth_cue, &scratch->gte_flag);
}

/* Project both ends and link the packet at their mean depth. */
static __inline__ void queue_flight_line(ProjectedQuadScratch *scratch, LINE_G2 *packet)
{
    scratch->start_depth = project_line_endpoint(scratch, LINE_TAIL);
    scratch->end_depth = project_line_endpoint(scratch, LINE_TIP);
    packet->x0 = scratch->screen[LINE_TAIL].parts.x;
    packet->y0 = scratch->screen[LINE_TAIL].parts.y;
    packet->x1 = scratch->screen[LINE_TIP].parts.x;
    packet->y1 = scratch->screen[LINE_TIP].parts.y;

    /* A line behind the last bucket is not drawn. */
    scratch->ot_index = (scratch->start_depth + scratch->end_depth) / 2;
    if (scratch->ot_index < GPU_ORDER_DEPTH_COUNT) {
        addPrim(&scratch->ordering_table[scratch->ot_index], packet);
    }
}

#endif
