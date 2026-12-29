#include "dungeon/player.h"

#include "common.h"
#include "shared/object_flags.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/effect/mesh.h"
#include "engine/camera.h"
#include "engine/effect.h"
#include "engine/entity.h"
#include "engine/node.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "slus/node_update_data.h"
#include "dungeon/level/floor_flags.h"



struct S_8003E2D8;

typedef struct S_8003E2D8 S_8003E2D8;

/* Draw callbacks receive a registered node's body (after its 0x20-byte header), position and sprite slots. */
typedef s32 (*Callback)();

#include "shared/actor_status_flags.h"
#include "shared/action_log_codes.h"
#include "engine/scene.h"
#include "town/player/overlay_height_data.h"

/* Updates and cleans the nodes, moves them and the view in update mode 0, and draws; in that mode a log restore
 * skips the drawing. */
void update_active_nodes_and_render_frame(void) {
    GameWork *work = &g_game_work;
    run_active_node_callbacks();
    if (object_flag_block.flags & OBJECT_REMOVE_PENDING) {
        remove_marked_active_nodes();
    }
    object_flag_block.flags = 0;
    if (node_update_mode == NODE_UPDATE_NORMAL) {
        integrate_active_node_vectors();
        if (system_update_flags & LOG_RESTORE) {
            return;
        }
        if (work->map.cells != 0) {
            run_view_callbacks();
            mark_tiles_in_view_direction();
            if (!(primary_actor_record->creature.state_flags & ACTOR_BLIND)) {
                render_map_cell_mesh();
            }
        }
    }
    dispatch_object_renderers();
    append_draw_mode_primitive();
    queue_framebuffer_strip_quads();
}

/* Queue draw settings and one 14-line strip each in two buckets of the current ordering table. */
void queue_framebuffer_strip_quads(void) {
    POLY_F4 *quad;
    s32 color_or_x;
    POLY_F4 *quad_6;
    POLY_F4 *quad_5;
    POLY_F4 *quad_4;
    s32 color_or_x_2;
    POLY_F4 *quad_3;
    s32 use_alternate;
    POLY_F4 *quad_2;
    GpuRectBuffer draw_area;
    u8 alternate_buffer;
    s16 saved_alternate;
    u16 strip_y;
    u16 other_strip_y;
    void *packet;
    GameWork *work;

    alternate_buffer = g_game_work.draw_buffer != upper_draw_context;
    packet = g_game_work.draw_buffer->packetCursor;
    SetDrawArea(packet, &g_game_work.draw_buffer->draw.clip);
    AddPrim(&g_game_work.draw_buffer->orderTag[464], packet);
    packet += DR_AREA_BYTES;
    SetDrawArea(packet, &g_game_work.draw_buffer->draw.clip);
    AddPrim(&g_game_work.draw_buffer->orderTag[496], packet);
    packet += DR_AREA_BYTES;
    SetPriority(packet, 0, 0);
    AddPrim(&g_game_work.draw_buffer->orderTag[496], packet);
    packet += DR_PRIO_BYTES;
    quad = packet;
    color_or_x = GPU_COLOR_WORD(GPU_POLY_F4 | GPU_CODE_SEMI_TRANS, GPU_RGB_BLACK);
    *(u32 *)&quad->red = color_or_x; /* BYTES: Channel stores change the quad setup. */
    color_or_x = 1;
    quad->x2 = color_or_x;
    quad->x0 = color_or_x;
    color_or_x = 0x100;
    quad->x1 = quad->x3 = color_or_x;
    work = &g_game_work;
    saved_alternate = alternate_buffer != 0;
    quad_6 = packet;
    if (saved_alternate != 0) {
        quad_6->y1 = OVERLAY_BUFFER_HEIGHT;
    } else {
        quad_6->y1 = 0x1C0;
    }
    quad_5 = packet;
    strip_y = quad_5->y1;
    setlen(quad_5, GPU_POLY_F4_LENGTH);
    quad_5->y0 = strip_y;
    quad_5->y3 = strip_y + 0xE;
    quad_5->y2 = strip_y + 0xE;
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += sizeof(POLY_F4);
    quad_4 = packet;
    color_or_x_2 = GPU_COLOR_WORD(GPU_POLY_F4 | GPU_CODE_SEMI_TRANS, GPU_RGB_BLACK);
    *(u32 *)&quad_4->red = color_or_x_2; /* BYTES: Channel stores change the quad setup. */
    color_or_x_2 = 1;
    quad_4->x2 = color_or_x_2;
    quad_4->x0 = color_or_x_2;
    color_or_x_2 = 0x100;
    quad_4->x1 = quad_4->x3 = color_or_x_2;
    quad_3 = packet;
    use_alternate = saved_alternate;
    if (use_alternate != 0) {
        quad_3->y1 = OVERLAY_BUFFER_HEIGHT;
    } else {
        quad_3->y1 = 0x1C0;
    }
    quad_2 = packet;
    other_strip_y = quad_2->y1;
    setlen(quad_2, GPU_POLY_F4_LENGTH);
    quad_2->y0 = other_strip_y;
    quad_2->y3 = other_strip_y + 0xE;
    quad_2->y2 = other_strip_y + 0xE;
    AddPrim(&work->draw_buffer->orderTag[464], packet);
    packet += sizeof(POLY_F4);
    SetPriority(packet, 0, 1);
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += DR_PRIO_BYTES;
    SetDrawMode(packet, 0, GPU_DITHER_OFF, BLEND_ADD, 0);
    AddPrim(&work->draw_buffer->orderTag[464], packet);
    packet += DR_MODE_BYTES;
    SetDrawMode(packet, 0, GPU_DITHER_OFF, BLEND_ADD, 0);
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += DR_MODE_BYTES;
    draw_area.words[0] = RECT_WORD(0x0, 0x1C0);
    draw_area.words[1] = RECT_WORD(0x100, 0x10);
    SetDrawArea(packet, &draw_area.rect);
    AddPrim(&work->draw_buffer->orderTag[464], packet);
    packet += DR_AREA_BYTES;
    SetDrawArea(packet, &draw_area.rect);
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += DR_AREA_BYTES;
    work->draw_buffer->packetCursor = packet;
}

/* Starting index in filtered_render_draw_callbacks for a covered scene. */
enum DrawCallbackOffset {
    COVERED_DRAW_CALLBACK_OFFSET = 9, /* Look up the callbacks allowed to draw while the scene is covered */
};

/* Run the node draw callbacks. With the scene covered or the player blind only listed ones run; else all, until the
 * packet buffer overflows. */
void dispatch_object_renderers(void)
{
    s32 slot_index;
    ObjectNodeHeader *node;
    Callback callback;
    if (dungeon_floor_flags & FLOOR_SCENE_COVERED) {
        s32 i;

        for (slot_index = 0; slot_index < DRAW_CALLBACK_COUNT; slot_index++) {
            callback = registered_draw_callbacks[slot_index];
            if (callback != 0) {
                node = registered_draw_objects[slot_index];
                if (node != 0) {
                    if (!(node->flags & NODE_SKIP_DRAW)) {
                        for (i = 0; ; i++) {
                            if (filtered_render_draw_callbacks[i + COVERED_DRAW_CALLBACK_OFFSET] == callback) {
                                callback(node + 1, node->position, node->sprite);
                                break;
                            }
                            if (filtered_render_draw_callbacks[i] == 0) {
                                break;
                            }
                        }
                    }
                } else {
                    registered_draw_callbacks[slot_index] = 0;
                }
            }
        }
        return;
    }

    if (primary_actor_record->creature.state_flags & ACTOR_BLIND) {
        s32 i;
        Callback *special_scan;

        ObjectNodeHeader *saved_next;

        for (i = 0; i < DRAW_CALLBACK_COUNT; i++) {
            Callback *special_start = filtered_render_draw_callbacks;

            callback = registered_draw_callbacks[i];
            if (callback != 0) {
                node = registered_draw_objects[i];
                if (node != 0) {
                    if (!(node->flags & NODE_SKIP_DRAW)) {
                        special_scan = special_start + 1;
                        if (*special_start == callback) {
                            node = &scene_object_list_anchor;
                            if (node->draw_prev != 0) {
                                saved_next = node->chain_next;
                                node->chain_next = 0;
                                callback(node + 1, node->position, node->sprite);
                                node->chain_next = saved_next;
                            }
                        } else {
                            for (;;) {
                                if (*special_scan == callback) {
                                    callback(node + 1, node->position, node->sprite);
                                    break;
                                }
                                if (*special_scan == 0) {
                                    break;
                                }
                                special_scan++;
                            }
                        }
                    }
                } else {
                    registered_draw_callbacks[i] = 0;
                }
            }
        }
        return;
    }

    for (slot_index = 0; slot_index < DRAW_CALLBACK_COUNT; slot_index++) {
        callback = registered_draw_callbacks[slot_index];
        if (callback != 0) {
            node = registered_draw_objects[slot_index];
            if (node != 0) {
                if (!(node->flags & NODE_SKIP_DRAW)) {
                    callback(node + 1, node->position, node->sprite);
                    if (is_frame_packet_arena_overflowed(g_game_work.draw_buffer->packetCursor) != 0) {
                        return;
                    }
                }
            } else {
                registered_draw_callbacks[slot_index] = 0;
            }
        }
    }
}
