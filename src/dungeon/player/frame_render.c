/* Update dungeon nodes and the view, draw the scene and queue two framebuffer strips. */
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
        if (work->map.cells != NULL) {
            run_view_callbacks();
            mark_tiles_in_view_direction();
            if (!(primary_actor_record->creature.state_flags & ACTOR_BLIND)) {
                draw_map_cell_mesh();
            }
        }
    }
    dispatch_object_renderers();
    append_draw_mode_primitive();
    queue_framebuffer_strip_quads();
}

/* Queue draw settings and one 14-line strip each in two buckets of the current ordering table. */
void queue_framebuffer_strip_quads(void) {
    DisplayFlatPacket *quad;
    DisplayFlatPacket *quad_5;
    DisplayFlatPacket *quad_2;
    DisplayFlatPacket *quad_4;
    GpuRectBuffer draw_area;
    u8 alternate_buffer;
    s16 saved_alternate;
    s16 strip_y;
    s16 other_strip_y;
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
    quad->color.word = GPU_COLOR_WORD(GPU_POLY_F4 | GPU_CODE_SEMI_TRANS, GPU_RGB_BLACK);
    quad->xy0.parts.x = quad->xy2.parts.x = 1;
    quad->xy1.parts.x = quad->xy3.parts.x = 256;
    work = &g_game_work;
    saved_alternate = alternate_buffer != 0;
    quad->xy1.parts.y = saved_alternate ? OVERLAY_BUFFER_HEIGHT : 448;
    quad_5 = packet;
    strip_y = quad_5->xy1.parts.y;
    setlen(quad_5, GPU_POLY_F4_LENGTH);
    quad_5->xy0.parts.y = strip_y;
    quad_5->xy2.parts.y = quad_5->xy3.parts.y = strip_y + 14;
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += sizeof(DisplayFlatPacket);
    quad_2 = packet;
    quad_2->color.word = GPU_COLOR_WORD(GPU_POLY_F4 | GPU_CODE_SEMI_TRANS, GPU_RGB_BLACK);
    quad_2->xy0.parts.x = quad_2->xy2.parts.x = 1;
    quad_2->xy1.parts.x = quad_2->xy3.parts.x = 256;
    quad_2->xy1.parts.y = saved_alternate ? OVERLAY_BUFFER_HEIGHT : 448;
    quad_4 = packet;
    other_strip_y = quad_4->xy1.parts.y;
    setlen(quad_4, GPU_POLY_F4_LENGTH);
    quad_4->xy0.parts.y = other_strip_y;
    quad_4->xy2.parts.y = quad_4->xy3.parts.y = other_strip_y + 14;
    AddPrim(&work->draw_buffer->orderTag[464], packet);
    packet += sizeof(DisplayFlatPacket);
    SetPriority(packet, 0, 1);
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += DR_PRIO_BYTES;
    SetDrawMode(packet, 0, GPU_DITHER_OFF, BLEND_ADD, NULL);
    AddPrim(&work->draw_buffer->orderTag[464], packet);
    packet += DR_MODE_BYTES;
    SetDrawMode(packet, 0, GPU_DITHER_OFF, BLEND_ADD, NULL);
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += DR_MODE_BYTES;
    draw_area.words[0] = RECT_WORD(0, 448);
    draw_area.words[1] = RECT_WORD(256, 16);
    SetDrawArea(packet, &draw_area.rect);
    AddPrim(&work->draw_buffer->orderTag[464], packet);
    packet += DR_AREA_BYTES;
    SetDrawArea(packet, &draw_area.rect);
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += DR_AREA_BYTES;
    work->draw_buffer->packetCursor = packet;
}

/* Starting index in filtered_render_draw_callbacks for a covered scene. */
#define COVERED_DRAW_CALLBACK_OFFSET 9 /* Look up the callbacks allowed to draw while the scene is covered */

/* Run the node draw callbacks. With the scene covered or the player blind only listed ones run; else all, until the
 * packet buffer overflows. */
void dispatch_object_renderers(void) {
    s32 slot_index;
    ObjectNodeHeader *node;
    Callback callback;
    if (dungeon_floor_flags & FLOOR_SCENE_COVERED) {
        s32 i;

        for (slot_index = 0; slot_index < DRAW_CALLBACK_COUNT; slot_index++) {
            callback = registered_draw_callbacks[slot_index];
            if (callback != NULL) {
                node = registered_draw_objects[slot_index];
                if (node != NULL) {
                    if (!(node->flags & NODE_SKIP_DRAW)) {
                        for (i = 0;; i++) {
                            if (filtered_render_draw_callbacks[i + COVERED_DRAW_CALLBACK_OFFSET] == callback) {
                                callback(node + 1, node->position, node->sprite);
                                break;
                            }
                            if (filtered_render_draw_callbacks[i] == NULL) {
                                break;
                            }
                        }
                    }
                } else {
                    registered_draw_callbacks[slot_index] = NULL;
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
            if (callback != NULL) {
                node = registered_draw_objects[i];
                if (node != NULL) {
                    if (!(node->flags & NODE_SKIP_DRAW)) {
                        special_scan = special_start + 1;
                        if (*special_start == callback) {
                            node = &scene_object_list_anchor;
                            if (node->draw_prev != NULL) {
                                saved_next = node->chain_next;
                                node->chain_next = NULL;
                                callback(node + 1, node->position, node->sprite);
                                node->chain_next = saved_next;
                            }
                        } else {
                            for (;;) {
                                if (*special_scan == callback) {
                                    callback(node + 1, node->position, node->sprite);
                                    break;
                                }
                                if (*special_scan == NULL) {
                                    break;
                                }
                                special_scan++;
                            }
                        }
                    }
                } else {
                    registered_draw_callbacks[i] = NULL;
                }
            }
        }
        return;
    }

    for (slot_index = 0; slot_index < DRAW_CALLBACK_COUNT; slot_index++) {
        callback = registered_draw_callbacks[slot_index];
        if (callback != NULL) {
            node = registered_draw_objects[slot_index];
            if (node != NULL) {
                if (!(node->flags & NODE_SKIP_DRAW)) {
                    callback(node + 1, node->position, node->sprite);
                    if (is_frame_packet_arena_overflowed(g_game_work.draw_buffer->packetCursor) != 0) {
                        return;
                    }
                }
            } else {
                registered_draw_callbacks[slot_index] = NULL;
            }
        }
    }
}
