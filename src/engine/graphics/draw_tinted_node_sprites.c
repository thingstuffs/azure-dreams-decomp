#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "sdk/libgte.h"
#include "shared/menu_display.h"
#include "shared/sprite_part_command.h"
#include "slus/display_commands.h"

/* Stack work area of draw_tinted_node_sprites; draw_tinted_node_sprites_scratch places it on the scratchpad stack.
 * The GTE calls take its matrices and vectors, apply_command_colors its command, tint and block copies. */
typedef struct TintedSpriteWork {
    /* 0x000 */ SpritePartTexture command; /* copy of the display command being drawn */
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
void draw_tinted_node_sprites(u8 *parent, struct CardDisplayNode *node)
{
    TintedSpriteWork work_buf;
    s32 packet_count;
    TintedSpriteWork *work;
    POLY_FT4 *packet;
    MATRIX *node_matrix;
    MATRIX *sprite_matrix;
    s32 opcode;
    u32 addr_mask;
    u32 size_mask;
    SpritePartTexture *cmd;
    MATRIX *parent_matrix = 0;
    SVECTOR *rotation;
    GpuContext *render_ctx;
    GameWork *render_state;

    node_matrix = &work_buf.node_matrix;
    sprite_matrix = &work_buf.sprite_matrix;
    addr_mask = 0xFFFFFF;
    render_state = &g_game_work;
    render_ctx = g_game_work.draw_buffer;
    size_mask = 0xFF000000;
    work = &work_buf;
    packet = render_ctx->packetCursor;
    work->ordering_table = render_ctx->orderTag;
    work->block_scale.vz = 0;
    PushMatrix();
    work->corners[3].vz = 0;
    work->corners[2].vz = 0;
    work->corners[1].vz = 0;
    work->corners[0].vz = 0;

    for (;;) {
        if (node != 0) {
            rotation = &work->rotation;
            work->parent_vector.unk0 = node->vector->unk0;
            work->parent_vector.unk4 = node->vector->unk4;
            parent_matrix = &work->parent_matrix;
            work->parent_vector.unk8 = node->vector->unk8;
            work->translation.vx = node->block->fields.x + (work->parent_vector.unk4 >> 16);
            work->translation.vy = node->block->fields.y + (s16)work->parent_vector.unk8;
            {
                s32 trans_z = node->block->fields.depth + (work->parent_vector.unk8 >> 16);
                /* BYTES: 2-word packed rotation copy into SVECTOR. */
                *(u32 *)&work->rotation.vx = work->parent_vector.unk0;
                /* BYTES: 2-word packed rotation copy into SVECTOR. */
                *(u32 *)&work->rotation.vz = work->parent_vector.unk4;
                work->translation.vz = trans_z;
            }
            RotMatrix(rotation, parent_matrix);
            TransMatrix(parent_matrix, &work->translation);
            work->parent_scale.vx = node->block->fields.scale_x;
            work->parent_scale.vy = node->block->fields.scale_y;
            work->parent_tint.word = node->block->words[0];
            work->parent_depth = node->block->fields.mode;

            for (;;) {
                node = *(MenuDisplayNode **)&node->next;
                if (node == 0) {
                    break;
                }
                cmd = *(SpritePartTexture **)node;
                if (cmd == 0) {
                    continue;
                }
                rotation = &work->rotation;
                work->block.words[0] = node->block->words[0];
                work->block.words[1] = node->block->words[1];
                work->block.words[2] = node->block->words[2];
                work->block.words[3] = node->block->words[3];
                /* BYTES: 2-word packed rotation copy from DisplayPositionWords into SVECTOR. */
                *(u32 *)&work->rotation.vx = node->vector->unk0;
                /* BYTES: 2-word packed rotation copy from DisplayPositionWords into SVECTOR. */
                *(u32 *)&work->rotation.vz = node->vector->unk4;
                RotMatrix(rotation, node_matrix);
                work->translation.vx = (node->vector->unk4 >> 16);
                work->translation.vy = (s16)node->vector->unk8;
                work->translation.vz = (node->vector->unk8 >> 16) + work->block.fields.depth;
                TransMatrix(node_matrix, &work->translation);
                CompMatrix(&work->parent_matrix, node_matrix, sprite_matrix);
                work->block_scale.vx = work->block.fields.scale_x;
                work->block_scale.vy = work->block.fields.scale_y;
                ScaleMatrix(sprite_matrix, &work->block_scale);
                ScaleMatrix(sprite_matrix, &work->parent_scale);
                SetRotMatrix(sprite_matrix);
                SetTransMatrix(sprite_matrix);

                do {
                    u32 command_payload;
                    /* BYTES: 3-word copy preserves load/store schedule; struct assignment changes bytes. */
                    ((u32 *)&work->command)[0] = ((u32 *)cmd)[0];
                    /* BYTES: 3-word copy preserves load/store schedule; struct assignment changes bytes. */
                    ((u32 *)&work->command)[1] = ((u32 *)cmd)[1];
                    /* BYTES: 3-word copy preserves load/store schedule; struct assignment changes bytes. */
                    command_payload = ((u32 *)&work->command)[2] = ((u32 *)cmd)[2];
                    if (command_payload != 0) {
                        if (work->command.flags & 1) {
                            s16 cx = work->block.fields.x - work->command.offset_x - work->translation.vx - ((u32)work->parent_vector.unk4 >> 16);
                            work->corners[2].vx = cx;
                            work->corners[0].vx = cx;
                            cx = cx - work->command.width;
                            work->corners[3].vx = cx;
                            work->corners[1].vx = cx;
                        } else {
                            s16 cx = work->block.fields.x + work->command.offset_x - work->translation.vx - ((u32)work->parent_vector.unk4 >> 16);
                            work->corners[2].vx = cx;
                            work->corners[0].vx = cx;
                            cx = cx + work->command.width;
                            work->corners[3].vx = cx;
                            work->corners[1].vx = cx;
                        }

                        if (work->command.flags & 2) {
                            s16 cy = work->block.fields.y - work->command.offset_y - work->translation.vy - (u16)work->parent_vector.unk8;
                            work->corners[1].vy = cy;
                            work->corners[0].vy = cy;
                            cy = cy - work->command.height;
                            work->corners[3].vy = cy;
                            work->corners[2].vy = cy;
                        } else {
                            s16 cy = work->block.fields.y + work->command.offset_y - work->translation.vy - (u16)work->parent_vector.unk8;
                            work->corners[1].vy = cy;
                            work->corners[0].vy = cy;
                            cy = cy + work->command.height;
                            work->corners[3].vy = cy;
                            work->corners[2].vy = cy;
                        }

                        gte_ldv3(&work->corners[0], &work->corners[1], &work->corners[2]);
                        gte_rtpt();
                        gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
                        gte_ldv0(&work->corners[3]);
                        gte_rtps();
                        gte_stsxy(&packet->x3);
                    }

                    opcode = work->command.code;
                    opcode &= 0xFC;
                    if (opcode == 0x2C) {
                        if (work->command.u0 + work->command.width >= 0x100) {
                            work->command.width = work->command.width - 1;
                        }
                        if (work->command.v0 + work->command.height >= 0x100) {
                            work->command.height = work->command.height - 1;
                        }
                        ((GpuLinkTag *)&packet->tag)->len = 9;
                        /* BYTES: packed RGB+code word store into POLY_FT4. */
                        *(u32 *)&packet->r0 = work->block.words[0];
                        multiply_rgb_tint_saturated(&packet->r0, &work->parent_tint);
                        {
                            u8 tex_u;
                            s32 screen_x0;
                            s32 screen_x1;
                            opcode = work->command.code;
                            tex_u = work->command.u0;
                            screen_x0 = packet->x0;
                            screen_x1 = packet->x1;
                            packet->code = opcode;
                            packet->u0 = tex_u;
                            {
                                opcode = work->command.clut;
                                tex_u = work->command.v0;
                                packet->clut = opcode;
                                packet->v0 = tex_u;
                                if (screen_x1 < screen_x0 || screen_x0 != packet->x2) {
                                    work->command.width = work->command.width - 1;
                                }
                            }
                        }
                        {
                            u8 tex_u = work->command.u0;
                            u8 tex_width = work->command.width;
                            u8 tex_v = work->command.v0;
                            s32 screen_y0 = packet->y0;
                            opcode = tex_u + tex_width;
                            packet->u3 = opcode;
                            packet->u1 = opcode;
                            packet->v1 = tex_v;
                            {
                                s32 screen_y2;
                                u16 tex_page;
                                tex_v = work->command.u0;
                                screen_y2 = packet->y2;
                                tex_page = work->command.tpage;
                                packet->tpage = tex_page;
                                packet->u2 = tex_v;
                                if (screen_y2 < screen_y0 || screen_y0 != packet->y1) {
                                    work->command.height = work->command.height - 1;
                                }
                            }
                        }
                        {
                            u8 tex_v = work->command.v0;
                            u8 tex_height = work->command.height;
                            opcode = tex_v + tex_height;
                            packet->v3 = opcode;
                            packet->v2 = opcode;
                        }
                        {
                            u32 *ot = (u32 *)((work->block.fields.mode << 2)
                                    + ((work->parent_depth << 2) + (long)work->ordering_table));
                            packet->tag = (packet->tag & size_mask) | (*ot & addr_mask);
                        }
                        {
                            u32 *ot = (u32 *)((work->block.fields.mode << 2)
                                    + ((work->parent_depth << 2) + (long)work->ordering_table));
                            *ot = (*ot & size_mask) | ((u32)packet & addr_mask);
                        }
                        {
                            u8 packet_words = packet->tag >> 24;
                            u8 *packet_end;
                            cmd++;
                            packet_end = (u8 *)packet + (packet_words << 2);
                            packet = (POLY_FT4 *)(packet_end + 4);
                        }
                    } else {
                        packet_count = 1;
                        cmd = apply_command_colors(&work->parent_tint, &work->block, packet, cmd, &work->command, &packet_count);
                        packet_count = packet_count - 1;
                        if (packet_count != -1) {
                            s32 stop_count = -1;
                            do {
                                {
                                    u32 *ot = (u32 *)((work->block.fields.mode << 2)
                                            + ((work->parent_depth << 2) + (long)work->ordering_table));
                                    packet->tag = (packet->tag & size_mask) | (*ot & addr_mask);
                                }
                                {
                                    u32 *ot = (u32 *)((work->block.fields.mode << 2)
                                            + ((work->parent_depth << 2) + (long)work->ordering_table));
                                    *ot = (*ot & size_mask) | ((u32)packet & addr_mask);
                                }
                                {
                                    s32 remaining;
                                    u8 packet_words;
                                    u8 *packet_end;
                                    remaining = packet_count;
                                    packet_words = packet->tag >> 24;
                                    remaining = remaining - 1;
                                    packet_end = (u8 *)packet + (packet_words << 2);
                                    packet = (POLY_FT4 *)(packet_end + 4);
                                    packet_count = remaining;
                                }
                            } while (packet_count != stop_count);
                        }
                        cmd++;
                    }
                } while (!(work->command.flags & 0x80));
            }
        }

        {
            ObjectNodeHeader *next_parent = NODE_HEADER(parent)->chain_next;
            if (next_parent != 0) {
                parent = NODE_BODY(next_parent);
                node = (MenuDisplayNode *)next_parent->sprite;
                continue;
            }
        }
        break;
    }
    PopMatrix();
    render_state->draw_buffer->packetCursor = packet;
}
