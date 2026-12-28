/* Object render dispatch and framebuffer strips */
#include "dungeon/player.h"

/* Private declarations retained from the member sources. */
/* Object render dispatch and framebuffer strips */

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

/* Updates and cleans active nodes, advances motion and the view, then dispatches object and
   framebuffer rendering. */
void update_active_nodes_and_render_frame(void) {
    GameWork *work = &g_game_work;
    run_active_node_callbacks();
    if (object_flag_block.flags & OBJECT_REMOVE_PENDING) {
        remove_marked_active_nodes();
    }
    object_flag_block.flags = 0;
    if (node_update_mode == 0) {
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
    s32 cmd_value;
    POLY_F4 *quad_6;
    POLY_F4 *quad_5;
    POLY_F4 *quad_4;
    s32 cmd_value_2;
    POLY_F4 *quad_3;
    s32 strip_top;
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
    packet += 0xC;
    SetDrawArea(packet, &g_game_work.draw_buffer->draw.clip);
    AddPrim(&g_game_work.draw_buffer->orderTag[496], packet);
    packet += 0xC;
    SetPriority(packet, 0, 0);
    AddPrim(&g_game_work.draw_buffer->orderTag[496], packet);
    packet += 0xC;
    quad = packet;
    cmd_value = GPU_COLOR_WORD(GPU_POLY_F4 | GPU_CODE_SEMI_TRANS, 0);
    *(u32 *)&quad->red = cmd_value; /* BYTES: Channel stores change the quad setup. */
    cmd_value = 1;
    quad->x2 = cmd_value;
    quad->x0 = cmd_value;
    cmd_value = 0x100;
    quad->x1 = quad->x3 = cmd_value;
    work = &g_game_work;
    saved_alternate = alternate_buffer != 0;
    quad_6 = packet;
    if (saved_alternate != 0) {
        quad_6->y1 = 0xE0;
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
    cmd_value_2 = GPU_COLOR_WORD(GPU_POLY_F4 | GPU_CODE_SEMI_TRANS, 0);
    *(u32 *)&quad_4->red = cmd_value_2; /* BYTES: Channel stores change the quad setup. */
    cmd_value_2 = 1;
    quad_4->x2 = cmd_value_2;
    quad_4->x0 = cmd_value_2;
    cmd_value_2 = 0x100;
    quad_4->x1 = quad_4->x3 = cmd_value_2;
    quad_3 = packet;
    strip_top = saved_alternate;
    if (strip_top != 0) {
        quad_3->y1 = 0xE0;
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
    packet += 0xC;
    SetDrawMode(packet, 0, 0, 0x20, 0);
    AddPrim(&work->draw_buffer->orderTag[464], packet);
    packet += 0xC;
    SetDrawMode(packet, 0, 0, 0x20, 0);
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += 0xC;
    draw_area.words[0] = RECT_WORD(0x0, 0x1C0);
    draw_area.words[1] = RECT_WORD(0x100, 0x10);
    SetDrawArea(packet, &draw_area.rect);
    AddPrim(&work->draw_buffer->orderTag[464], packet);
    packet += 0xC;
    SetDrawArea(packet, &draw_area.rect);
    AddPrim(&work->draw_buffer->orderTag[496], packet);
    packet += 0xC;
    work->draw_buffer->packetCursor = packet;
}

/* Run the node draw callbacks. With the scene covered or the player blind only listed ones run; else all, until the
 * packet buffer overflows. */
void dispatch_object_renderers(void)
{
    s32 slot_index;
    ObjectNodeHeader *entry_m;
    Callback callback;
    if (dungeon_floor_flags & FLOOR_SCENE_COVERED) {
        s32 i;

        for (slot_index = 0; slot_index < DRAW_CALLBACK_COUNT; slot_index++) {
            callback = registered_draw_callbacks[slot_index];
            if (callback != 0) {
                entry_m = registered_draw_objects[slot_index];
                if (entry_m != 0) {
                    if (!(entry_m->flags & NODE_SKIP_DRAW)) {
                        for (i = 0; ; i++) {
                            if (filtered_render_draw_callbacks[i + 9] == callback) {
                                callback(entry_m + 1, entry_m->position, entry_m->sprite);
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

        ObjectNodeHeader *saved;

        for (i = 0; i < DRAW_CALLBACK_COUNT; i++) {
            Callback *special_start = filtered_render_draw_callbacks;

            callback = registered_draw_callbacks[i];
            if (callback != 0) {
                entry_m = registered_draw_objects[i];
                if (entry_m != 0) {
                    if (!(entry_m->flags & NODE_SKIP_DRAW)) {
                        special_scan = special_start + 1;
                        if (*special_start == callback) {
                            entry_m = &scene_object_list_anchor;
                            if (entry_m->draw_prev != 0) {
                                saved = entry_m->chain_next;
                                entry_m->chain_next = 0;
                                callback(entry_m + 1, entry_m->position, entry_m->sprite);
                                entry_m->chain_next = saved;
                            }
                        } else {
                            for (;;) {
                                if (*special_scan == callback) {
                                    callback(entry_m + 1, entry_m->position, entry_m->sprite);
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
            entry_m = registered_draw_objects[slot_index];
            if (entry_m != 0) {
                if (!(entry_m->flags & NODE_SKIP_DRAW)) {
                    callback(entry_m + 1, entry_m->position, entry_m->sprite);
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
