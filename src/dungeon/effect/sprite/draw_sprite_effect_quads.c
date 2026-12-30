#include "common.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics/sprite_packet.h"
#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_part_command.h"

/* Build visible textured quads for the matching sprite and link them into the ordering table. */
void *draw_sprite_effect_quads(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *parent,
                               SpritePartCommand *placement, SpriteQuadPacket *packet) {
    SpriteQuadScratch *scratch;
    s32 index;
    BlockSpriteBody *sprite_block;
    SpriteFrameState *entry;
    SpritePartCommand *part_command;

    sprite_block = NULL;
    scratch = SPRITE_SCRATCH;
    for (index = 0; index < actor->action_count; index++) {
        ObjectNodeHeader *block_node = actor->action_data.nodes[index];
        if (block_node != NULL) {
            sprite_block = NODE_BODY(block_node);
            if (placement->clut == sprite_block->source_id) {
                break;
            }
        }
    }
    for (index = 0; index < sprite_block->entry_count; index++) {
        entry = &sprite_block->entries[index];
        part_command = entry->source;
        for (;;) {
            if (!(part_command->flags & SPRITE_PART_CALLBACK)) {
                s16 edge_x;
                s16 placed_x;
                s16 edge_y;
                s16 placed_y;

                scratch->uv_u_start = part_command->data.texture.u0;
                scratch->uv_v_start = part_command->data.texture.v0;
                scratch->uv_u_extent = part_command->data.texture.width;
                scratch->uv_v_extent = part_command->data.texture.height;
                if ((part_command->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                    edge_x = -part_command->offset_x - scratch->extent_x;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
                    edge_x -= scratch->uv_u_extent;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
                } else {
                    edge_x = part_command->offset_x + scratch->extent_x;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
                    edge_x += scratch->uv_u_extent;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
                }
                if ((placement->flags ^ parent->flags) & SPRITE_PART_FLIP_X) {
                    placed_x = scratch->vertices[2].vx - placement->offset_x;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = placed_x;
                    placed_x = scratch->vertices[3].vx - placement->offset_x;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = placed_x;
                } else {
                    placed_x = scratch->vertices[2].vx + placement->offset_x;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = placed_x;
                    placed_x = scratch->vertices[3].vx + placement->offset_x;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = placed_x;
                }
                if ((part_command->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                    edge_y = -part_command->offset_y - scratch->extent_y;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = edge_y;
                    edge_y -= scratch->uv_v_extent;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = edge_y;
                } else {
                    edge_y = part_command->offset_y - scratch->extent_y;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = edge_y;
                    edge_y += scratch->uv_v_extent;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = edge_y;
                }
                if ((placement->flags ^ parent->flags) & SPRITE_PART_FLIP_Y) {
                    placed_y = scratch->vertices[1].vy - placement->offset_y;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = placed_y;
                    placed_y = scratch->vertices[3].vy - placement->offset_y;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = placed_y;
                } else {
                    placed_y = scratch->vertices[1].vy + placement->offset_y;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = placed_y;
                    placed_y = scratch->vertices[3].vy + placement->offset_y;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = placed_y;
                }
                RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2],
                              &scratch->vertices[3], &scratch->projected_vertices[0].word,
                              &scratch->projected_vertices[1].word, &scratch->projected_vertices[2].word,
                              &scratch->projected_vertices[3].word, &scratch->depth_cue, &scratch->gte_flag);
                packet->xy0.parts.x = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
                packet->xy0.parts.y = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
                packet->xy1.parts.x = scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
                packet->xy1.parts.y = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
                packet->xy2.parts.x = scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
                packet->xy2.parts.y = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
                packet->xy3.parts.x = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
                packet->xy3.parts.y = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
                if (SPRITE_ON_SCREEN(packet->xy0.parts.x, packet->xy0.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy1.parts.x, packet->xy1.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy2.parts.x, packet->xy2.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy3.parts.x, packet->xy3.parts.y)) {
                    u16 blend_mode;

                    setlen(packet, GPU_POLY_FT4_LENGTH);
                    scratch->uv_u_extent += scratch->uv_u_start;
                    if (scratch->uv_u_extent & SPRITE_UV_OVERFLOW_BIT) {
                        scratch->uv_u_extent -= 1;
                    }
                    scratch->uv_v_extent += scratch->uv_v_start;
                    if (scratch->uv_v_extent & SPRITE_UV_OVERFLOW_BIT) {
                        scratch->uv_v_extent -= 1;
                    }
                    scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
                    scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                    packet->tex0.word =
                        (scratch->uv_v_start + scratch->uv_u_start) + ((parent->clut + part_command->clut) << 16);
                    packet->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
                    blend_mode = parent->tpage_abr;
                    if (blend_mode != 0) {
                        packet->tex1.halves.attr = blend_mode + (part_command->tpage & ~BLEND_MASK);
                    } else {
                        packet->tex1.halves.attr = part_command->tpage;
                    }
                    packet->tex2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
                    packet->tex3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;
                    if (packet->xy0.parts.x > packet->xy3.parts.x) {
                        packet->tex1.bytes.u--;
                        packet->tex3.bytes.u--;
                    }
                    if (packet->xy0.parts.y > packet->xy3.parts.y) {
                        packet->tex2.bytes.v--;
                        packet->tex3.bytes.v--;
                    }
                    entry->color.c.cd = part_command->code;
                    if (entry->flags & SPRITE_SET_SEMI_TRANS) {
                        if (entry->flags & SPRITE_SEMI_TRANS) {
                            entry->color.c.cd |= GPU_CODE_SEMI_TRANS;
                        } else {
                            entry->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
                        }
                    }
                    if (entry->flags & BLOCK_SPRITE_RAW_TEXTURE) {
                        entry->color.c.cd |= GPU_CODE_RAW_TEXTURE;
                    } else {
                        entry->color.c.cd &= ~GPU_CODE_RAW_TEXTURE;
                    }
                    packet->color.word = entry->color.word;
                    if (!(sprite_block->flags & BLOCK_SPRITES_HIDDEN)) {
                        addPrim(scratch->ordering_table + scratch->sort_depth, packet);
                    }
                    packet++;
                }
            }
            if ((s8)part_command->flags < 0) {
                break;
            }
            part_command++;
        }
    }
    return packet;
}
