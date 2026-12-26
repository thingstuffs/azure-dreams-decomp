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
void draw_tinted_node_sprites(void *parent, struct MenuDisplayNode *node)
{
    TintedSpriteWork work_buf;
    s32 packet_count;
    TintedSpriteWork *work;
    SpriteQuadPacket *packet;
    MATRIX *node_matrix;
    MATRIX *sprite_matrix;
    s32 opcode;
    SpritePartTexture *cmd;
    MATRIX *parent_matrix = 0;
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

        if (node != 0) {
            s32 trans_z;

            work->parent_vector.rotation_xy = node->vector->words.rotation_xy;
            work->parent_vector.rotation_z_offset_x = node->vector->words.rotation_z_offset_x;
            parent_matrix = &work->parent_matrix;
            work->parent_vector.offset_yz = node->vector->words.offset_yz;
            work->translation.vx = node->block->fields.x + (work->parent_vector.rotation_z_offset_x >> 16);
            work->translation.vy = node->block->fields.y + (s16)work->parent_vector.offset_yz;
            trans_z = node->block->fields.depth + (work->parent_vector.offset_yz >> 16);
            /* BYTES: two components are copied as one word; copied as members they are stored as halfwords. */
            *(u32 *)&work->rotation.vx = work->parent_vector.rotation_xy;
            /* BYTES: two components are copied as one word; copied as members they are stored as halfwords. */
            *(u32 *)&work->rotation.vz = work->parent_vector.rotation_z_offset_x;
            work->translation.vz = trans_z;
            RotMatrix(&work->rotation, parent_matrix);
            TransMatrix(parent_matrix, &work->translation);
            work->parent_scale.vx = node->block->fields.scale_x;
            work->parent_scale.vy = node->block->fields.scale_y;
            work->parent_tint.word = node->block->words[0];
            work->parent_depth = node->block->fields.mode;

            for (;;) {
                node = node->next;
                if (node == 0) {
                    break;
                }
                cmd = node->draw_commands;
                if (cmd == 0) {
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
                    u32 command_payload;
                    /* BYTES: the three words are copied one by one; a struct assignment does not match. */
                    ((u32 *)&work->command)[0] = ((u32 *)cmd)[0];
                    /* BYTES: the three words are copied one by one; a struct assignment does not match. */
                    ((u32 *)&work->command)[1] = ((u32 *)cmd)[1];
                    /* BYTES: the three words are copied one by one; a struct assignment does not match. */
                    command_payload = ((u32 *)&work->command)[2] = ((u32 *)cmd)[2];
                    if (command_payload != 0) {
                        if (work->command.flags & 1) {
                            s16 cx = work->block.fields.x - work->command.offset_x - work->translation.vx - ((u32)work->parent_vector.rotation_z_offset_x >> 16);
                            work->corners[0].vx = work->corners[2].vx = cx;
                            cx -= work->command.width;
                            work->corners[1].vx = work->corners[3].vx = cx;
                        } else {
                            s16 cx = work->block.fields.x + work->command.offset_x - work->translation.vx - ((u32)work->parent_vector.rotation_z_offset_x >> 16);
                            work->corners[0].vx = work->corners[2].vx = cx;
                            cx += work->command.width;
                            work->corners[1].vx = work->corners[3].vx = cx;
                        }

                        if (work->command.flags & 2) {
                            s16 cy = work->block.fields.y - work->command.offset_y - work->translation.vy
                                - work->parent_vector.offset_yz;
                            work->corners[0].vy = work->corners[1].vy = cy;
                            cy -= work->command.height;
                            work->corners[2].vy = work->corners[3].vy = cy;
                        } else {
                            s16 cy = work->block.fields.y + work->command.offset_y - work->translation.vy
                                - work->parent_vector.offset_yz;
                            work->corners[0].vy = work->corners[1].vy = cy;
                            cy += work->command.height;
                            work->corners[2].vy = work->corners[3].vy = cy;
                        }

                        gte_ldv3(&work->corners[0], &work->corners[1], &work->corners[2]);
                        gte_rtpt();
                        gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
                        gte_ldv0(&work->corners[3]);
                        gte_rtps();
                        gte_stsxy(&packet->x3);
                    }

                    if ((work->command.code & 0xFC) == 0x2C) {
                        u8 tex_u;
                        s32 screen_x0;
                        u8 tex_v;
                        s32 screen_y0;
                        if (work->command.u0 + work->command.width >= 0x100) {
                            work->command.width--;
                        }
                        if (work->command.v0 + work->command.height >= 0x100) {
                            work->command.height--;
                        }
                        setlen(packet, 9);
                        packet->color.word = work->block.words[0];
                        multiply_rgb_tint_saturated(&packet->color.c.r, &work->parent_tint);
                        opcode = work->command.code;
                        tex_u = work->command.u0;
                        screen_x0 = packet->x0;
                        packet->color.c.code = opcode;
                        packet->tex0.bytes.u = tex_u;
                        opcode = work->command.clut;
                        tex_u = work->command.v0;
                        packet->tex0.halves.attr = opcode;
                        packet->tex0.bytes.v = tex_u;
                        if (packet->x1 < screen_x0 || screen_x0 != packet->x2) {
                            work->command.width--;
                        }
                        tex_v = work->command.v0;
                        screen_y0 = packet->y0;
                        opcode = work->command.u0 + work->command.width;
                        packet->tex1.bytes.u = packet->tex3.bytes.u = opcode;
                        packet->tex1.bytes.v = tex_v;
                        tex_v = work->command.u0;
                        packet->tex1.halves.attr = work->command.tpage;
                        packet->tex2.bytes.u = tex_v;
                        if (packet->y2 < screen_y0 || screen_y0 != packet->y1) {
                            work->command.height--;
                        }
                        packet->tex2.bytes.v = packet->tex3.bytes.v = work->command.v0 + work->command.height;
                        addPrim(work->ordering_table + work->parent_depth + work->block.fields.mode, packet);
                        cmd++;
                        packet = (SpriteQuadPacket *)(&packet->tag + packet->tag.len + 1);
                    } else {
                        packet_count = 1;
                        cmd = apply_command_colors(&work->parent_tint, &work->block.color, packet, cmd, &work->command, &packet_count);
                        while (--packet_count != -1) {
                            addPrim(work->ordering_table + work->parent_depth + work->block.fields.mode, packet);
                            packet = (SpriteQuadPacket *)(&packet->tag + packet->tag.len + 1);
                        }
                        cmd++;
                    }
                    /* the end mark, read as an unsigned byte: a signed test changes the load */
                } while (!((u8)work->command.flags & 0x80));
            }
        }

        next_parent = NODE_HEADER(parent)->chain_next;
        if (next_parent == 0) {
            break;
        }
        parent = NODE_BODY(next_parent);
        node = (MenuDisplayNode *)next_parent->sprite;
    }
    PopMatrix();
    render_state->draw_buffer->packetCursor = packet;
}
