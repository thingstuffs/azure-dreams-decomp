#include "sdk/libgpu.h"
#include "common.h"
#include "engine/graphics/sprite_scratch.h"
#include "town/line_packets.h"
#include "town/scene.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/collection.h"
#include "shared/object_node.h"

/* Build projected primitives and draw modes for linked records and add them to the ordering table. */
s32 old_snowball_draw_gradient_lines(TownCollectionLine *first_record, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    s16 ot_slot;
    GradientLinePacket *primitive;
    DR_MODE *draw_mode;
    GradientLinePacket *primitive_cursor;
    DR_MODE *mode_cursor;
    TownCollectionLine *record;
    ObjectNodeHeader *next;
    DevkitMinigameDrawBuffer **render_root;
    s32 *screen_coords;
    s16 *depths;
    u16 *transform_scratch;
    DevkitMinigameDrawBuffer *line_buffer;
    DevkitMinigameDrawBuffer *mode_buffer;
    DevkitMinigameDrawBuffer *line_pool;
    DevkitMinigameDrawBuffer *mode_pool;

    record = first_record;
    render_root = &devkit_game_work.draw_buffer;
    screen_coords = POINT_LIST_SCRATCH->screen_xy;
    depths = POINT_LIST_SCRATCH->depths;
    transform_scratch = POINT_LIST_SCRATCH->gte_discard;
    for (;;) {
        func_8006BFA0(record->points, screen_coords, depths, transform_scratch, transform_scratch, 2);
        primitive_cursor = 0;
        line_pool = *render_root;
        primitive = line_pool->packet_cursor;
        line_buffer = *render_root;
        if (primitive != 0) {
            primitive_cursor = primitive + 1 <= (GradientLinePacket *)(line_pool + 1) ? primitive + 1 : 0;
        }
        line_buffer->packet_cursor = primitive_cursor;

        mode_cursor = 0;
        mode_pool = *render_root;
        draw_mode = mode_pool->packet_cursor;
        mode_buffer = *render_root;
        if (draw_mode != 0) {
            mode_cursor = draw_mode + 1 <= (DR_MODE *)(mode_pool + 1) ? draw_mode + 1 : 0;
        }
        mode_buffer->packet_cursor = mode_cursor;

        /* BUG: The cursor is null once the packet storage is full; see DevkitMinigameDrawBuffer. */
        func_8006F49C(draw_mode, 0, 0, func_8006D9DC(0, 0, 0, 0) & 0xFFFF, 0);
        /* BUG: The cursor is null once the packet storage is full; see DevkitMinigameDrawBuffer. */
        primitive->color0.word = record->colors[0].word;
        primitive->color1.word = record->colors[1].word;
        func_8006DD4C(primitive);
        func_8006DBBC(primitive, 1);
        primitive->xy0 = screen_coords[0];
        primitive->xy1 = screen_coords[1];
        ot_slot = depths[0] < depths[1] ? depths[0] >> 3 : depths[1] >> 3;
        addPrim(&(*render_root)->buckets[ot_slot], primitive);
        addPrim(&(*render_root)->buckets[ot_slot], draw_mode);
        next = NODE_HEADER(record)->chain_next;
        if (next == 0) {
            break;
        }
        record = NODE_BODY(next);
    }
    return 0;
}
