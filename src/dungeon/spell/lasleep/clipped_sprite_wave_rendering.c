/* Rotated sprite scanline rendering and clipping rectangle setup. */
#include "shared/sprite_frame_state.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/spell/lasleep/orb_trail_and_scatter.h"
#include "dungeon/spell/lasleep/clipped_sprite_wave_rendering.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect.h"
#include "shared/sprite_part_command.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_node.h"
#include "town/player/overlay_height_data.h"

#define WAVE_PRODUCT_SHIFT 16

static __inline__ SpriteQuadPacket *queue_priority_change(PriorityAndQuad *change,
                                                          SpriteQuadScratch *scratch, s32 mask) {
    SetPriority(&change->priority, 0, mask);
    addPrim(scratch->ordering_table, &change->priority);
    return &change->quad;
}

static __inline__ void set_rotated_quad_transform(SpriteQuadScratch *scratch, const SpriteFrameState *sprite,
                                                  const GameWork *work) {
    scratch->input.vx = work->view.camera_rotation.parts.camera_rotation_x;
    scratch->input.vy = work->view.camera_rotation.parts.camera_rotation_y;
    scratch->input.vz = work->view.camera_rotation.parts.viewAngle;

    /* Adjust the Y rotation by the view angle's deviation from the nearest of eight directions. */
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z - scratch->input.vy;
    scratch->angles.vy = ((scratch->input.vz + ANGLE_STEP / 2) & (ANGLE_STEP - 1)) - ANGLE_STEP / 2 + sprite->angle_y;

    /* The matrix translation restores the pivot subtracted in build_rotated_quad_vertices. */
    scratch->extent_x = scratch->matrix_D0.t[0] = sprite->offset_x;
    scratch->extent_y = scratch->matrix_D0.t[1] = sprite->offset_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);

    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = ONE;
    ScaleMatrix(&scratch->matrix_D0, &scratch->input);
    CompMatrix(&effect_view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
}

static __inline__ void set_rotated_quad_columns(SpriteQuadScratch *scratch, s16 first, s16 second) {
    scratch->vertices[0].vx = scratch->vertices[2].vx = first;
    scratch->vertices[1].vx = scratch->vertices[3].vx = second;
}

static __inline__ void set_rotated_quad_rows(SpriteQuadScratch *scratch, s16 first, s16 second) {
    scratch->vertices[0].vy = scratch->vertices[1].vy = first;
    scratch->vertices[2].vy = scratch->vertices[3].vy = second;
}

static __inline__ void build_rotated_quad_vertices(SpriteQuadScratch *scratch, const SpritePartCommand *part) {
    s16 x_edge;
    s16 y_edge;

    scratch->uv_u_start = part->data.texture.u0;
    scratch->uv_v_start = part->data.texture.v0;
    scratch->uv_u_extent = part->data.texture.width;
    scratch->uv_v_extent = part->data.texture.height;

    /* A part flip and a sprite flip on the same axis cancel. */
    if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
        x_edge = -part->offset_x - scratch->extent_x;
        set_rotated_quad_columns(scratch, x_edge, x_edge - scratch->uv_u_extent);
    } else {
        x_edge = part->offset_x - scratch->extent_x;
        set_rotated_quad_columns(scratch, x_edge, x_edge + scratch->uv_u_extent);
    }

    if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
        y_edge = -part->offset_y - scratch->extent_y;
        set_rotated_quad_rows(scratch, y_edge, y_edge - scratch->uv_v_extent);
    } else {
        y_edge = part->offset_y - scratch->extent_y;
        set_rotated_quad_rows(scratch, y_edge, y_edge + scratch->uv_v_extent);
    }
}

static __inline__ void project_rotated_quad(SpriteQuadPacket *packet, SpriteQuadScratch *scratch) {
    RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                  &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                  &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                  &scratch->depth_cue, &scratch->gte_flag);

    packet->xy0.parts.x = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
    packet->xy0.parts.y = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
    packet->xy1.parts.x = scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
    packet->xy1.parts.y = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
    packet->xy2.parts.x = scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
    packet->xy2.parts.y = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
    packet->xy3.parts.x = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
    packet->xy3.parts.y = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
    packet->tag.len = GPU_POLY_FT4_LENGTH;
}

static __inline__ void fill_rotated_quad_packet(SpriteQuadPacket *packet, SpriteQuadScratch *scratch,
                                                SpriteFrameState *sprite, const SpritePartCommand *part) {
    /* Replace width and height with inclusive ends, then pack V above U. */
    mesh_extent_to_last_texel(&scratch->uv_u_extent, scratch->uv_u_start);
    mesh_extent_to_last_texel(&scratch->uv_v_extent, scratch->uv_v_start);
    scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
    scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;

    /* A nonzero sprite palette replaces or offsets the part palette. */
    if (sprite->clut != 0) {
        if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
            packet->tex0.halves.attr = sprite->clut;
        } else {
            packet->tex0.halves.attr = sprite->clut + part->clut;
        }
    } else {
        packet->tex0.halves.attr = part->clut;
    }
    packet->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
    packet->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;

    /* A sprite blend override replaces just the blend bits on the part page. */
    if (sprite->tpage_abr != 0) {
        packet->tex1.halves.attr = sprite->tpage_abr + (part->tpage & ~BLEND_MASK);
    } else {
        packet->tex1.halves.attr = part->tpage;
    }
    packet->tex2.halves.uv = scratch->uv_v_extent | scratch->uv_u_start;
    packet->tex3.halves.uv = scratch->uv_v_extent | scratch->uv_u_extent;

    /* On a reversed axis only corner 3 steps back. Its neighbor gets the old byte. */
    if (packet->xy0.parts.x > packet->xy3.parts.x) {
        packet->tex1.bytes.u = packet->tex3.bytes.u--;
    }
    if (packet->xy0.parts.y > packet->xy3.parts.y) {
        packet->tex2.bytes.v = packet->tex3.bytes.v--;
    }

    /* Apply the sprite transparency override to the part command. */
    sprite->color.c.cd = part->code;
    if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
        if (scratch->sprite_flags & SPRITE_SEMI_TRANS) {
            sprite->color.c.cd |= GPU_CODE_SEMI_TRANS;
        } else {
            sprite->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
        }
    }
    packet->color.word = sprite->color.word;
}

static __inline__ s32 wave_x_offset(const OrbChildEffect *effect, s32 row, s32 phase) {
    return (rsin(phase) * effect->row_amplitudes[row]) >> WAVE_PRODUCT_SHIFT;
}

static __inline__ s32 displace_wave_row(SpriteQuadPacket *packet, const OrbChildEffect *effect,
                                        s32 row_index, s32 wave_phase) {
    /* The two edges share an amplitude. Return the phase used for the bottom edge. */
    packet->xy0.parts.x += wave_x_offset(effect, row_index, wave_phase);
    packet->xy1.parts.x += wave_x_offset(effect, row_index, wave_phase);
    wave_phase += effect->row_phase_step;
    if (wave_phase > ANGLE_FULL_TURN) {
        wave_phase -= ANGLE_FULL_TURN;
    }
    packet->xy2.parts.x += wave_x_offset(effect, row_index, wave_phase);
    packet->xy3.parts.x += wave_x_offset(effect, row_index, wave_phase);
    return wave_phase;
}

static __inline__ void queue_texture_row(SpriteQuadPacket *packet, const SpriteQuadPacket *strip,
                                         SpriteQuadScratch *scratch) {
    /* Map one texture row onto one screen line. */
    packet->xy0.parts.y = strip->xy0.parts.y;
    packet->xy1.parts.y = strip->xy0.parts.y;
    packet->xy2.parts.y = strip->xy0.parts.y + 1;
    packet->xy3.parts.y = strip->xy0.parts.y + 1;
    packet->tex0.bytes.v = strip->tex0.bytes.v;
    packet->tex1.bytes.v = strip->tex0.bytes.v;
    packet->tex2.bytes.v = strip->tex0.bytes.v + 1;
    packet->tex3.bytes.v = strip->tex0.bytes.v + 1;
    addPrim(scratch->ordering_table, packet);
}

/* Project each textured part once. Queue one strip per scanline with a
 * horizontal wave offset at each edge. A callback can supply its own packets. */
void draw_rotated_effect_quads(SignedPair16 *screen_pos, OrbChildEffect *effect, u32 *ordering_tag, u32 draw_mode) {
    s16 priority_mode = draw_mode;
    SpriteFrameState *sprite = NODE_HEADER(effect)->sprite;
    ObjectPosition *callback_position = NODE_HEADER(effect)->position;
    GameWork *work = &g_game_work;
    SpritePartCommand *part = sprite->source;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    SpriteQuadPacket *packet;
    PriorityAndQuad *change;

    /* The textured parts share a plane and a single ordering table entry. */
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[0].vz = scratch->vertices[1].vz =
        scratch->vertices[2].vz = scratch->vertices[3].vz = 0;
    packet = work->draw_buffer->packetCursor;
    change = work->draw_buffer->packetCursor;
    scratch->ordering_table = ordering_tag;
    scratch->sort_depth = 0;

    /* Projection adds the geometry offset back to each corner. */
    scratch->screen_origin.point.x = screen_pos->x - SPRITE_GEOM_OFFSET_X;
    scratch->screen_origin.point.y = screen_pos->y - SPRITE_GEOM_OFFSET_Y;

    /* addPrim prepends, so the GPU sees this priority change after the rows. */
    if (priority_mode != 0) {
        packet = queue_priority_change(change, scratch, 0);
    }

    effect_view_matrix.t[2] = work->view.projection_distance;
    PushMatrix();
    set_rotated_quad_transform(scratch, sprite, work);

    /* Texture data and callbacks share the same command slot. */
    scratch->sprite_flags = sprite->flags;
    for (;; part++) {
        if (!(part->flags & SPRITE_PART_CALLBACK)) {
            SpriteQuadPacket base_quad;
            SpriteQuadPacket strip_quad;
            s32 row_index;
            s32 wave_phase;

            build_rotated_quad_vertices(scratch, part);
            project_rotated_quad(packet, scratch);
            fill_rotated_quad_packet(packet, scratch, sprite, part);

            /* Restart the wave for each part. Keep its projected X coordinates
             * in base_quad and advance Y and texture V in strip_quad. */
            base_quad = *packet;
            strip_quad = base_quad;
            row_index = 0;
            wave_phase = effect->wave_phase;
            do {
                /* BYTES: The copy supplies the same length. Dropping this store compiles to other code. */
                packet->tag.len = GPU_POLY_FT4_LENGTH;
                *packet = base_quad;
                wave_phase = displace_wave_row(packet, effect, row_index, wave_phase);
                queue_texture_row(packet, &strip_quad, scratch);

                /* Always draw one row. Corner 2 sets the exclusive Y limit for later rows. */
                row_index++;
                strip_quad = *packet;
                strip_quad.xy0.parts.y++;
                strip_quad.tex0.bytes.v++;
                packet++;

                /* Step from the bottom edge to the next top edge. */
                wave_phase += effect->row_phase_step;
                if (wave_phase > ANGLE_FULL_TURN) {
                    wave_phase -= ANGLE_FULL_TURN;
                }
            } while (strip_quad.xy0.parts.y < base_quad.xy2.parts.y);
        } else {
            SpritePartCallback draw_callback = part->data.callback;

            if (draw_callback != NULL) {
                packet = draw_callback(effect, callback_position, sprite, part, packet);
            }
        }

        /* SPRITE_PART_LAST is the sign bit, even on a callback command. */
        if ((s8)part->flags < 0) {
            break;
        }
    }

    if (priority_mode != 0) {
        change = (PriorityAndQuad *)packet;
        packet = queue_priority_change(change, scratch, 1);
    }

    PopMatrix();
    work->draw_buffer->packetCursor = packet;
}

/* Queues clipping packets around the effect draw and optionally clears the supplied rectangle. */
void draw_effect_and_restore_clip(OrbChildEffect *ramp, GpuRectBuffer *clip_rect, SignedPair16 *screen_pos,
                                  u16 clear_rect, s16 draw_mode) {
    SignedPair16 draw_pos;
    s32 draw_y;
    s32 rect_y;
    DR_AREA *clip_packet;

    u32 *order_table;
    GpuContext **state_slot = &g_game_work.draw_buffer;
    GpuContext *draw_page;
    GpuContext *packet_page;
    s16 lower_buffer;

    draw_page = g_game_work.draw_buffer;
    clip_packet = draw_page->packetCursor;
    lower_buffer = draw_page != upper_draw_context;
    draw_page->packetCursor = clip_packet + 1;
    SetDrawArea(clip_packet, &g_game_work.draw_buffer->draw.clip);
    order_table = &draw_page->orderTag[GPU_ORDER_BEFORE_SCENE];
    addPrim(order_table, clip_packet);

    draw_pos.x = screen_pos->x;
    draw_y = screen_pos->y;
    if (lower_buffer != 0) {
        draw_y -= OVERLAY_BUFFER_HEIGHT;
    }
    draw_pos.y = draw_y;
    draw_rotated_effect_quads(&draw_pos, ramp, order_table, draw_mode);

    if (clear_rect != 0) {
        SpriteClipFillPacket *fill_packet;

        packet_page = g_game_work.draw_buffer;
        fill_packet = packet_page->packetCursor;
        packet_page->packetCursor = fill_packet + 1;
        fill_packet->command = GPU_COLOR_WORD(GPU_TILE, GPU_RGB_BLACK);
        fill_packet->tag.len = GPU_TILE_LENGTH;
        fill_packet->xy.parts.x = clip_rect->rect.x;
        rect_y = clip_rect->rect.y;
        if (lower_buffer != 0) {
            rect_y -= OVERLAY_BUFFER_HEIGHT;
        }
        fill_packet->xy.parts.y = rect_y;
        fill_packet->size = clip_rect->words[1];
        addPrim(order_table, fill_packet);
    }

    packet_page = *state_slot;
    clip_packet = packet_page->packetCursor;
    packet_page->packetCursor = clip_packet + 1;
    SetDrawArea(clip_packet, &clip_rect->rect);
    addPrim(order_table, clip_packet);
}
