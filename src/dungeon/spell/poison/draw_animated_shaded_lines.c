#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect/flight_line.h"

/* Draw Poison's eight lines, which end on a circle around the target. All tips travel there together, then the
 * tails follow. */
s32 draw_animated_shaded_lines(SpiralEffectController *effect, SpriteFrameState *unused_sprite)
{
    GameWork *work = &g_game_work;
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    LINE_G2 *packet;
    Fixed1616 delta;
    s32 angle;
    s32 timer;
    s32 i;

    scratch->ordering_table = &work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    for (i = DIRECTION_COUNT - 1; i >= 0; i--) {
        /* Reserve the packet even if its depth later keeps it out of the ordering table. */
        packet = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = packet + 1;
        setlen(packet, GPU_LINE_G2_LENGTH);
        packet->code = GPU_LINE_G2;

        scratch->vertices[LINE_TAIL].vx = effect->saved.x.w.i;
        scratch->vertices[LINE_TAIL].vy = effect->saved.y.w.i;
        scratch->vertices[LINE_TAIL].vz = effect->saved.z.w.i;
        angle = (i * 3 % DIRECTION_COUNT) << DIRECTION_SHIFT;
        scratch->vertices[LINE_TIP].vx = effect->target[0].w.i + ((rsin(angle) * 2) >> 8);
        scratch->vertices[LINE_TIP].vy = effect->target[1].w.i + ((rcos(angle) * 2) >> 8);
        scratch->vertices[LINE_TIP].vz = effect->target[2].w.i;

        timer = effect->timer;
        switch (timer) {
        case FLIGHT_LINE_EXTEND_FIRST ... FLIGHT_LINE_EXTEND_LAST:
            /* Hold the gray tail at the release point while the tip advances. */
            ADVANCE_LINE_ENDPOINT(scratch->vertices, LINE_TIP, effect->timer, delta);
            shade_moving_tip(packet, effect->timer);
            break;

        case FLIGHT_LINE_FULL:
            set_gray_tail(packet);
            set_violet_tip(packet, LINE_VIOLET_RED);
            break;

        case FLIGHT_LINE_RETRACT_FIRST ... FLIGHT_LINE_RETRACT_LAST:
            /* Hold the violet tip in its place until the tail catches up. */
            ADVANCE_LINE_ENDPOINT(scratch->vertices, LINE_TAIL, effect->timer, delta);
            shade_moving_tail(packet, effect->timer, LINE_VIOLET_RED);
            break;
        }

        queue_flight_line(scratch, packet);
    }
    return 0;
}
