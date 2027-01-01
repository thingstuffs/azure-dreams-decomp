#include "sdk/libgpu.h"
#include "common.h"
#include "engine/graphics/sprite_scratch.h"
#include "town/line_packets.h"
#include "town/scene.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/collection.h"
#include "shared/object_node.h"

/* Build projected primitives and draw modes for linked records and add them to the ordering table. */
s32 old_snowball_draw_gradient_lines(TownCollectionLine *first_record, struct ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite) {
    s16 ot_slot;
    GradientLinePacket *primitive;
    DR_MODE *draw_mode;
    GradientLinePacket *primitive_cursor;
    DR_MODE *mode_cursor;
    TownCollectionLine *line;
    ObjectNodeHeader *next;
    DevkitMinigameDrawBuffer **render_root;
    s32 *screen_coords;
    s16 *depths;
    u16 *transform_scratch;
    DevkitMinigameDrawBuffer *line_buffer;
    DevkitMinigameDrawBuffer *mode_buffer;
    DevkitMinigameDrawBuffer *line_pool;
    DevkitMinigameDrawBuffer *mode_pool;

    line = first_record;
    render_root = &devkit_game_work.draw_buffer;
    screen_coords = POINT_LIST_SCRATCH->screen_xy;
    depths = POINT_LIST_SCRATCH->depths;
    transform_scratch = POINT_LIST_SCRATCH->gte_discard;
    for (;;) {
        old_minigame_RotTransPersN(line->points, screen_coords, depths, transform_scratch, transform_scratch, 2);
        primitive_cursor = NULL;
        line_pool = *render_root;
        primitive = line_pool->packet_cursor;
        line_buffer = *render_root;
        if (primitive != NULL) {
            void *packet_end = primitive + 1;
            void *storage_end = &line_pool->packets[sizeof(line_pool->packets)];

            if (packet_end <= storage_end) {
                primitive_cursor = primitive + 1;
            }
        }
        line_buffer->packet_cursor = primitive_cursor;

        mode_cursor = NULL;
        mode_pool = *render_root;
        draw_mode = mode_pool->packet_cursor;
        mode_buffer = *render_root;
        if (draw_mode != NULL) {
            void *packet_end = draw_mode + 1;
            void *storage_end = &mode_pool->packets[sizeof(mode_pool->packets)];

            if (packet_end <= storage_end) {
                mode_cursor = draw_mode + 1;
            }
        }
        mode_buffer->packet_cursor = mode_cursor;

        /* BUG: Overruns clear the DevkitMinigameDrawBuffer cursor. Exact fits leave it one past. */
        old_minigame_SetDrawMode(draw_mode, 0, GPU_DITHER_OFF,
                                 old_minigame_GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0) & 0xFFFF, 0);
        primitive->vertices[0].color.word = line->colors[0].word;
        primitive->vertices[1].color.word = line->colors[1].word;
        old_minigame_SetLineG2(primitive);
        old_minigame_SetSemiTrans(primitive, GPU_SEMITRANS_ON);
        primitive->vertices[0].xy = screen_coords[0];
        primitive->vertices[1].xy = screen_coords[1];
        ot_slot = depths[0] < depths[1] ? depths[0] >> 3 : depths[1] >> 3;
        addPrim(&(*render_root)->buckets[ot_slot], primitive);
        addPrim(&(*render_root)->buckets[ot_slot], draw_mode);
        next = NODE_HEADER(line)->chain_next;
        if (next == NULL) {
            break;
        }
        line = NODE_BODY(next);
    }
    return 0;
}
