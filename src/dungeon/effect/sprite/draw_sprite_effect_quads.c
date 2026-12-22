#include "common.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_part_command.h"

/* Build visible textured quads for the matching sprite and link them into the ordering table. */
void *draw_sprite_effect_quads(u8 *sprite_list, ObjectPosition *position, SpriteFrameState *render_state_addr, SpritePartCommand *placement, POLY_FT4 *packet_buf)
{
    s16 sprite_count;
    SpriteQuadScratch *scratch;
    s32 index;

    BlockSpriteBody *sprite;
    POLY_FT4 *packet;
    SpriteFrameState *part;
    SpritePartCommand *quad;
    s32 bottom_y;

    sprite = 0;
    index = 0;
    packet = packet_buf;
    scratch = SPRITE_SCRATCH;
    sprite_count = *((s16 *) (sprite_list + 0x9E));
    for (; index < sprite_count; index++) {
        ObjectNodeHeader *sprite_entry = *((ObjectNodeHeader **)(sprite_list + 0xA4));
        if (sprite_entry != 0) {
            sprite = NODE_BODY(sprite_entry);
            if (placement->clut == sprite->source_id) {
                break;
            }
        }
        sprite_list += 4;
    }
    index = 0;
    if (sprite->entry_count > 0) {
        do {
            part = &sprite->entries[index];
            quad = part->source;
            for (;;) {
                if (!(quad->flags & 0x20)) {
                    s16 x_3;
                    u8 quad_flags;
                    s16 x_2;
                    s16 y_3;
                    u8 quad_flags_2;
                    s16 y_2;
                    s32 pair_visible;
                    s32 clip_test;
                    s32 corner_visible;
                    s32 third_visible;
                    s32 any_visible;

                    scratch->uv_u_start = quad->data.texture.u0;
                    scratch->uv_v_start = quad->data.texture.v0;
                    scratch->uv_u_extent = quad->data.texture.width;
                    scratch->uv_v_extent = quad->data.texture.height;
                    quad_flags = quad->flags;
                    if ((quad_flags ^ scratch->sprite_flags) & 1) {
                        s32 width;
                        x_3 = -quad->offset_x - scratch->extent_x;
                        width = (u16)scratch->uv_u_extent;
                        scratch->vertices[2].vx = x_3;
                        scratch->vertices[0].vx = x_3;
                        x_3 -= width;
                        scratch->vertices[3].vx = x_3;
                        scratch->vertices[1].vx = x_3;
                    }
                    else {
                        s32 width;
                        width = (u16)scratch->uv_u_extent;
                        x_3 = quad->offset_x + scratch->extent_x;
                        scratch->vertices[2].vx = x_3;
                        scratch->vertices[0].vx = x_3;
                        x_3 += width;
                        scratch->vertices[3].vx = x_3;
                        scratch->vertices[1].vx = x_3;
                    }
                    if ((placement->flags ^ render_state_addr->flags) & 1) {
                        x_2 = scratch->vertices[2].vx - placement->offset_x;
                        scratch->vertices[2].vx = x_2;
                        scratch->vertices[0].vx = x_2;
                        x_2 = scratch->vertices[3].vx - placement->offset_x;
                        scratch->vertices[3].vx = x_2;
                        scratch->vertices[1].vx = x_2;
                    }
                    else {
                        x_2 = scratch->vertices[2].vx + placement->offset_x;
                        scratch->vertices[2].vx = x_2;
                        scratch->vertices[0].vx = x_2;
                        x_2 = scratch->vertices[3].vx + placement->offset_x;
                        scratch->vertices[3].vx = x_2;
                        scratch->vertices[1].vx = x_2;
                    }
                    quad_flags_2 = quad->flags;
                    if ((quad_flags_2 ^ scratch->sprite_flags) & 2) {
                        s32 width;
                        y_3 = -quad->offset_y - scratch->extent_y;
                        width = (u16)scratch->uv_v_extent;
                        scratch->vertices[1].vy = y_3;
                        scratch->vertices[0].vy = y_3;
                        y_3 -= width;
                        scratch->vertices[3].vy = y_3;
                        scratch->vertices[2].vy = y_3;
                    }
                    else {
                        s32 width;
                        width = (u16)scratch->uv_v_extent;
                        y_3 = quad->offset_y - scratch->extent_y;
                        scratch->vertices[1].vy = y_3;
                        scratch->vertices[0].vy = y_3;
                        y_3 += width;
                        scratch->vertices[3].vy = y_3;
                        scratch->vertices[2].vy = y_3;
                    }
                    if ((placement->flags ^ render_state_addr->flags) & 2) {
                        y_2 = scratch->vertices[1].vy - placement->offset_y;
                        scratch->vertices[1].vy = y_2;
                        scratch->vertices[0].vy = y_2;
                        y_2 = scratch->vertices[3].vy - placement->offset_y;
                        scratch->vertices[3].vy = y_2;
                        scratch->vertices[2].vy = y_2;
                    }
                    else {
                        y_2 = scratch->vertices[1].vy + placement->offset_y;
                        scratch->vertices[1].vy = y_2;
                        scratch->vertices[0].vy = y_2;
                        y_2 = scratch->vertices[3].vy + placement->offset_y;
                        scratch->vertices[3].vy = y_2;
                        scratch->vertices[2].vy = y_2;
                    }
                    RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                        (s32 *)&scratch->projected_vertices[0], (s32 *)&scratch->projected_vertices[1], (s32 *)&scratch->projected_vertices[2], (s32 *)&scratch->projected_vertices[3],
                        &scratch->depth_cue,
                        &scratch->gte_flag);
                    packet->x0 = scratch->projected_vertices[0].x + scratch->screen_origin.x;
                    packet->y0 = scratch->projected_vertices[0].y + scratch->screen_origin.y;
                    packet->x1 = scratch->projected_vertices[1].x + scratch->screen_origin.x;
                    packet->y1 = scratch->projected_vertices[1].y + scratch->screen_origin.y;
                    packet->x2 = scratch->projected_vertices[2].x + scratch->screen_origin.x;
                    packet->y2 = scratch->projected_vertices[2].y + scratch->screen_origin.y;
                    packet->x3 = scratch->projected_vertices[3].x + scratch->screen_origin.x;
                    bottom_y = scratch->projected_vertices[3].y + scratch->screen_origin.y;
                    packet->y3 = bottom_y;
                    pair_visible = 0;
                    if ((u16)(packet->x0 + 0x20) < 0x181U) {
                        clip_test = (u16)(packet->y0 + 0x20);
                        pair_visible = clip_test < 0x121U;
                    }
                    corner_visible = 0;
                    if ((u16)(packet->x1 + 0x20) < 0x181U) {
                        corner_visible = (u16)(packet->y1 + 0x20) < 0x121U;
                    }
                    third_visible = 0;
                    clip_test = (u16)(packet->x2 + 0x20);
                    pair_visible |= corner_visible;
                    if (clip_test < 0x181U) {
                        clip_test = (u16)(packet->y2 + 0x20);
                        third_visible = clip_test < 0x121U;
                    }
                    corner_visible = 0;
                    any_visible = pair_visible | third_visible;
                    if ((u16)(packet->x3 + 0x20) < 0x181U) {
                        corner_visible = ((u16) (bottom_y + 0x20)) < 0x121U;
                    }
                    clip_test = any_visible | corner_visible;
                    if (clip_test != 0) {
                        u16 blend_mode;
                        u16 tpage;
                        s32 bottom_right_uv;
                        s32 right_x;
                        s32 count_or_x;
                        u16 part_flags;
                        u8 flags_3;
                        u8 flags_2;

                        setlen(packet, 9);
                        scratch->uv_u_extent += scratch->uv_u_start;
                        if (scratch->uv_u_extent & 0x100) {
                            scratch->uv_u_extent -= 1;
                        }
                        scratch->uv_v_extent += scratch->uv_v_start;
                        if (scratch->uv_v_extent & 0x100) {
                            scratch->uv_v_extent -= 1;
                        }
                        scratch->uv_v_extent <<= 8;
                        scratch->uv_v_start <<= 8;
                        /* BYTES: The first UV pair and palette selector are stored together. Separate members generate two byte stores and one halfword store. */
                        *(s32 *)&packet->u0 = (scratch->uv_v_start + scratch->uv_u_start)
                            + ((render_state_addr->clut
                            + quad->clut) << 16);
                        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                        *(s16 *)&packet->u1 =
                            ((u16)scratch->uv_v_start) + ((u16)scratch->uv_u_extent);
                        blend_mode = render_state_addr->tpage_abr;
                        if (blend_mode != 0) {
                            tpage = blend_mode + (quad->tpage & 0xFF9F);
                        }
                        else {
                            tpage = quad->tpage;
                        }
                        packet->tpage = tpage;
                        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                        *(s16 *)&packet->u2 =
                            ((u16)scratch->uv_v_extent) + ((u16)scratch->uv_u_start);
                        bottom_right_uv = (u16)scratch->uv_v_extent;
                        bottom_right_uv += (u16)scratch->uv_u_extent;
                        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                        *(s16 *)&packet->u3 = bottom_right_uv;
                        count_or_x = packet->x0;
                        right_x = packet->x3;
                        if (right_x < count_or_x) {
                            packet->u1 -= 1;
                            packet->u3 -= 1;
                        }
                        if (packet->y0 > packet->y3) {
                            packet->v2 -= 1;
                            packet->v3 -= 1;
                        }
                        part_flags = part->flags;
                        flags_3 = quad->code;
                        part->color.c.code = flags_3;
                        if (part_flags & SPRITE_SET_SEMI_TRANS) {
                            u8 draw_flags;
                            if (part_flags & SPRITE_SEMI_TRANS) {
                                draw_flags = flags_3 | 2;
                            }
                            else {
                                draw_flags = flags_3 & 0xFD;
                            }
                            part->color.c.code = draw_flags;
                        }
                        if ((part->flags) & 0x10) {
                            flags_2 = (part->color.c.code) | 1;
                        }
                        else {
                            flags_2 = (part->color.c.code) & 0xFE;
                        }
                        part->color.c.code = flags_2;
                        /* BYTES: Sprite RGB and command are copied with one word load and store. Separate members copy four individual bytes. */
                        *(s32 *)&packet->r0 = part->color.word;
                        if (!(sprite->flags & 0x8000)) {
                            addPrim(scratch->ordering_table + scratch->sort_depth, packet);
                        }
                        packet++;
                    }
                }
                if (((s8) quad->flags) < 0) {
                    break;
                }
                quad++;
            }
            index += 1;
        } while (index < sprite->entry_count);

    }
    return packet;
}
