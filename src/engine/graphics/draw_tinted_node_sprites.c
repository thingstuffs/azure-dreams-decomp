#include "shared/gpu_packets.h"
#include "engine/graphics/sprite_packet.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "sdk/libgte.h"
#include "shared/menu_display.h"
#include "shared/sprite_part_command.h"
#include "slus/display_commands.h"
#include "engine/graphics/sprite_scratch.h"

/* Stack work area of draw_tinted_node_sprites; draw_tinted_node_sprites_scratch places it on the scratchpad stack.
 * The GTE calls take its matrices and vectors, build_tinted_command_packet its command, tint and block copies. */
typedef struct TintedSpriteWork {
    /* 0x000 */ CommandSlot command; /* copy of the display command being drawn */
    /* 0x00C */ u8 pad_00C[0xC];
    /* 0x018 */ u32 *ordering_table; /* current frame context's ordering table */
    /* 0x01C */ u8 pad_01C[4];
    /* 0x020 */ VECTOR translation; /* TransMatrix input of the parent and child matrices */
    /* 0x030 */ VECTOR block_scale; /* ScaleMatrix scale from the child block */
    /* 0x040 */ VECTOR parent_scale; /* ScaleMatrix scale from the parent block */
    /* 0x050 */ SVECTOR rotation; /* RotMatrix angles */
    /* 0x058 */ SVECTOR corners[4]; /* quad corners loaded into the GTE for perspective transform */
    /* 0x078 */ SpriteColor parent_tint; /* colour word of the parent block, the first tint */
    /* 0x07C */ MATRIX sprite_matrix; /* parent matrix composed with the child matrix and both scales */
    /* 0x09C */ u8 pad_09C[0xC];
    /* 0x0A8 */ MenuDisplayBlock block; /* copy of the child node's block; its colour word is the second tint */
    /* 0x0B8 */ DisplayPositionWords parent_vector;
    /* 0x0C4 */ MATRIX parent_matrix;
    /* 0x0E4 */ MATRIX node_matrix;
    /* 0x104 */ u8 pad_104[8];
    /* 0x10C */ s32 parent_depth; /* ordering depth byte of the parent block */
} TintedSpriteWork;

/* Transform and tint sprites from node lists, then link their packets into the ordering table. */
void draw_tinted_node_sprites(void *parent, struct MenuDisplayNode *node) {
    TintedSpriteWork work_buf;
    s32 packet_count;
    TintedSpriteWork *work;
    SpriteQuadPacket *packet;
    MATRIX *node_matrix;
    MATRIX *sprite_matrix;
    s32 code_clut_or_right_u;
    CommandSlot *cmd;
    GpuContext *render_ctx;
    GameWork *render_state;

    node_matrix = &work_buf.node_matrix;
    sprite_matrix = &work_buf.sprite_matrix;
    render_state = &g_game_work;
    render_ctx = g_game_work.draw_buffer;
    work = &work_buf;
    packet = render_ctx->packetCursor;
    work->ordering_table = render_ctx->orderTag;
    work->block_scale.vz = 0;
    PushMatrix();
    work->corners[1].vz = work->corners[2].vz = work->corners[3].vz = 0;
    work->corners[0].vz = 0;

    for (;;) {
        ObjectNodeHeader *next_parent;

        if (node != NULL) {
            s32 trans_z;

            work->parent_vector.rotation_xy = node->vector->words.rotation_xy;
            work->parent_vector.rotation_z_offset_x = node->vector->words.rotation_z_offset_x;
            work->parent_vector.offset_yz = node->vector->words.offset_yz;
            work->translation.vx = node->block->fields.x + (work->parent_vector.rotation_z_offset_x >> 16);
            work->translation.vy = node->block->fields.y + (s16)work->parent_vector.offset_yz;
            trans_z = node->block->fields.depth + (work->parent_vector.offset_yz >> 16);
            /* BYTES: two components are copied as one word; copied as members they are stored as halfwords. */
            *(u32 *)&work->rotation.vx = work->parent_vector.rotation_xy;
            /* BYTES: two components are copied as one word; copied as members they are stored as halfwords. */
            *(u32 *)&work->rotation.vz = work->parent_vector.rotation_z_offset_x;
            work->translation.vz = trans_z;
            RotMatrix(&work->rotation, &work->parent_matrix);
            TransMatrix(&work->parent_matrix, &work->translation);
            work->parent_scale.vx = node->block->fields.scale_x;
            work->parent_scale.vy = node->block->fields.scale_y;
            work->parent_tint.word = node->block->words[0];
            work->parent_depth = node->block->fields.order;

            for (;;) {
                node = node->next;
                if (node == NULL) {
                    break;
                }
                cmd = node->draw_commands;
                if (cmd == NULL) {
                    continue;
                }
                work->block.words[0] = node->block->words[0];
                work->block.words[1] = node->block->words[1];
                work->block.words[2] = node->block->words[2];
                work->block.words[3] = node->block->words[3];
                /* BYTES: two components are copied as one word; copied as members they are stored as halfwords. */
                *(u32 *)&work->rotation.vx = node->vector->words.rotation_xy;
                /* BYTES: two components are copied as one word; copied as members they are stored as halfwords. */
                *(u32 *)&work->rotation.vz = node->vector->words.rotation_z_offset_x;
                RotMatrix(&work->rotation, node_matrix);
                work->translation.vx = (node->vector->words.rotation_z_offset_x >> 16);
                work->translation.vy = (s16)node->vector->words.offset_yz;
                work->translation.vz = (node->vector->words.offset_yz >> 16) + work->block.fields.depth;
                TransMatrix(node_matrix, &work->translation);
                CompMatrix(&work->parent_matrix, node_matrix, sprite_matrix);
                work->block_scale.vx = work->block.fields.scale_x;
                work->block_scale.vy = work->block.fields.scale_y;
                ScaleMatrix(sprite_matrix, &work->block_scale);
                ScaleMatrix(sprite_matrix, &work->parent_scale);
                SetRotMatrix(sprite_matrix);
                SetTransMatrix(sprite_matrix);

                do {
                    work->command.words[0] = cmd->words[0];
                    work->command.words[1] = cmd->words[1];
                    work->command.words[2] = cmd->words[2];
                    if (work->command.words[2] != 0) {
                        if (work->command.common.flags & DISPLAY_MIRROR_X) {
                            s16 cx = work->block.fields.x - work->command.common.x - work->translation.vx -
                                     ((u32)work->parent_vector.rotation_z_offset_x >> 16);
                            work->corners[0].vx = work->corners[2].vx = cx;
                            cx -= work->command.common.width;
                            work->corners[1].vx = work->corners[3].vx = cx;
                        } else {
                            s16 cx = work->block.fields.x + work->command.common.x - work->translation.vx -
                                     ((u32)work->parent_vector.rotation_z_offset_x >> 16);
                            work->corners[0].vx = work->corners[2].vx = cx;
                            cx += work->command.common.width;
                            work->corners[1].vx = work->corners[3].vx = cx;
                        }

                        if (work->command.common.flags & DISPLAY_MIRROR_Y) {
                            s16 cy = work->block.fields.y - work->command.common.y - work->translation.vy -
                                     work->parent_vector.offset_yz;
                            work->corners[0].vy = work->corners[1].vy = cy;
                            cy -= work->command.common.height;
                            work->corners[2].vy = work->corners[3].vy = cy;
                        } else {
                            s16 cy = work->block.fields.y + work->command.common.y - work->translation.vy -
                                     work->parent_vector.offset_yz;
                            work->corners[0].vy = work->corners[1].vy = cy;
                            cy += work->command.common.height;
                            work->corners[2].vy = work->corners[3].vy = cy;
                        }

                        gte_ldv3(&work->corners[0], &work->corners[1], &work->corners[2]);
                        gte_rtpt();
                        gte_stsxy3(&packet->xy0.parts.x, &packet->xy1.parts.x, &packet->xy2.parts.x);
                        gte_ldv0(&work->corners[3]);
                        gte_rtps();
                        gte_stsxy(&packet->xy3.parts.x);
                    }

                    if ((work->command.common.code & GPU_PRIMITIVE_MASK) == GPU_POLY_FT4) {
                        u8 tex0_coord;
                        s32 screen_x0;
                        u8 edge_coord;
                        s32 screen_y0;
                        if (work->command.common.texture.u0 + work->command.common.width >= SPRITE_UV_OVERFLOW_BIT) {
                            work->command.common.width--;
                        }
                        if (work->command.common.texture.v0 + work->command.common.height >= SPRITE_UV_OVERFLOW_BIT) {
                            work->command.common.height--;
                        }
                        setlen(packet, GPU_POLY_FT4_LENGTH);
                        packet->color.word = work->block.words[0];
                        multiply_rgb_tint_saturated(&packet->color.c.r, &work->parent_tint);
                        code_clut_or_right_u = work->command.common.code;
                        tex0_coord = work->command.common.texture.u0;
                        screen_x0 = packet->xy0.parts.x;
                        packet->color.c.cd = code_clut_or_right_u;
                        packet->tex0.bytes.u = tex0_coord;
                        code_clut_or_right_u = work->command.common.texture.clut;
                        tex0_coord = work->command.common.texture.v0;
                        packet->tex0.halves.attr = code_clut_or_right_u;
                        packet->tex0.bytes.v = tex0_coord;
                        if (packet->xy1.parts.x < screen_x0 || screen_x0 != packet->xy2.parts.x) {
                            work->command.common.width--;
                        }
                        edge_coord = work->command.common.texture.v0;
                        screen_y0 = packet->xy0.parts.y;
                        code_clut_or_right_u = work->command.common.texture.u0 + work->command.common.width;
                        packet->tex1.bytes.u = packet->tex3.bytes.u = code_clut_or_right_u;
                        packet->tex1.bytes.v = edge_coord;
                        edge_coord = work->command.common.texture.u0;
                        packet->tex1.halves.attr = work->command.common.texture.tpage;
                        packet->tex2.bytes.u = edge_coord;
                        if (packet->xy2.parts.y < screen_y0 || screen_y0 != packet->xy1.parts.y) {
                            work->command.common.height--;
                        }
                        packet->tex2.bytes.v = packet->tex3.bytes.v =
                            work->command.common.texture.v0 + work->command.common.height;
                        addPrim(work->ordering_table + work->parent_depth + work->block.fields.order, packet);
                        cmd++;
                        packet = (SpriteQuadPacket *)(&packet->tag + packet->tag.len + 1);
                    } else {
                        packet_count = 1;
                        cmd = build_tinted_command_packet(&work->parent_tint, &work->block.fields.color, packet, cmd,
                                                          &work->command, &packet_count);
                        while (--packet_count != -1) {
                            addPrim(work->ordering_table + work->parent_depth + work->block.fields.order, packet);
                            packet = (SpriteQuadPacket *)(&packet->tag + packet->tag.len + 1);
                        }
                        cmd++;
                    }
                } while (!(work->command.common.flags & DISPLAY_LAST));
            }
        }

        next_parent = NODE_HEADER(parent)->chain_next;
        if (next_parent == NULL) {
            break;
        }
        parent = NODE_BODY(next_parent);
        node = (MenuDisplayNode *)next_parent->sprite;
    }
    PopMatrix();
    render_state->draw_buffer->packetCursor = packet;
}
