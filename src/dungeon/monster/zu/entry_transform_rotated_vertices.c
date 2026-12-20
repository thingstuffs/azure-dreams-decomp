#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/vector.h"
#include "dungeon/effect/motion.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "dungeon/monster/zu.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
typedef struct S_80F90E88_1 {
    s32 unk_00;
    s32 unk_04;
    u16 unk_08;
    s16 unk_0A;
    s32 unk_0C;
    u16 unk_10;
    s16 unk_12;
    s32 unk_14;
    s16 unk_18;
    s16 unk_1A;
    s32 unk_1C;
    s16 unk_20;
    s16 unk_22;
} S_80F90E88_1;

typedef struct {
    ScreenPoint16 xy;
    s32 z;
} ScreenPoint;

/*
 * Projects each linked effect into two color-gradient quads and queues them with a drawing-mode
 * packet by depth.
 */
s32 draw_linked_gradient_quads(CylindricalEffectWork *object, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR work[2];
    VertexTransformRequest transform_rec;
    void *transform;
    ScreenPoint screen;
    CylindricalEffectWork *effect;
    s32 *z_ptr;
    SVECTOR *points;
    s32 max_xy;
    s32 min_xy;
    s32 address_mask;
    S_80F90E88_1 *quad;
    s32 *draw_mode;
    ObjectNodeHeader *next_node;
    s32 bottom_y;
    s32 color;
    s32 side;
    u32 depth;
    SVECTOR *endpoint;
    s32 half_width;
    s32 left_offset;
    u16 view_angle;
    s16 coord;
    u32 coord_bits;
    s32 hi_mask;
    s32 ot_offset;
    s32 mode_ot_offset;
    u16 center_x;
    s32 upper;
    s32 merged; /* The draw base reuses this temporary for packed screen bounds. */
    GameWork *gw;
    s32 link;
    s32 ot_entry_address;

    points = work;
    z_ptr = &screen.z;
    address_mask = 0x00FFFFFF;
    hi_mask = 0xFFFF0000;
    gw = &g_game_work;
draw_object:
    screen.z = 8;
    half_width = (u16) screen.z;
    side = 1;
    effect = object;
    left_offset = -half_width;
    endpoint = &points[1];
set_endpoint:
    endpoint->vx = half_width;
    if (side != 0) {
        endpoint->vx = left_offset;
        endpoint->vz = 0;
    } else {
        endpoint->vz = 0;
    }
    endpoint->vy = 0;
    side--;
    endpoint--;
    if (side >= 0) goto set_endpoint;
    transform = &transform_rec;
    view_angle = gw->view.camera_rotation.parts.viewAngle;
    transform_rec.rotation.vy = 0;
    transform_rec.rotation.vx = 0;
    transform_rec.source = points;
    transform_rec.destination = points;
    transform_rec.rotation.vz = -view_angle;
    transform_rec.translation = *(SVECTOR *)&effect->origin_x;
    transform_rec.count = 2;
    transform_rec.rotation_mode = 0;
    transform_rotated_vertices(transform);
    min_xy &= 0xFFFF;
    max_xy &= 0xFFFF;
    side = 1;
    min_xy |= 0x75300000;
    min_xy &= hi_mask;
    min_xy |= 0x7530;
    max_xy |= 0x8AD00000;
    max_xy &= hi_mask;
    max_xy |= 0x8AD0;
project_endpoint:
    /* RotTransPers writes both screen coordinates through one word output. */
    depth = RotTransPers(&points[side], (s32 *)&screen.xy, z_ptr, z_ptr);
    depth -= 4;
    coord = screen.xy.vx;
    coord_bits = (u16) screen.xy.vx;
    if ((s16) max_xy < coord) {
        max_xy &= hi_mask;
        merged = coord_bits | max_xy;
        max_xy = merged;
    }
    if (coord < (s16) min_xy) {
        min_xy &= hi_mask;
        merged = coord_bits | min_xy;
        min_xy = merged;
    }
    coord = screen.xy.vy;
    coord_bits = (u16) screen.xy.vy;
    if ((max_xy >> 0x10) < coord) {
        upper = coord_bits << 0x10;
        max_xy &= 0xFFFF;
        max_xy |= upper;
    }
    if (coord < (min_xy >> 0x10)) {
        upper = coord_bits << 0x10;
        min_xy &= 0xFFFF;
        min_xy |= upper;
    }
    side--;
    if (side >= 0) goto project_endpoint;
    if (depth < 0x1E0U) {
        GpuContext *entry;

        half_width = (u32) max_xy << 16;
        half_width >>= 16;
        half_width += (s16) min_xy;
        half_width >>= 1;
        screen.z = half_width;
        side = 1;
        bottom_y = max_xy >> 0x10;
        ot_offset = depth * 4;
        do {
            quad = gw->draw_buffer->packetCursor;
            gw->draw_buffer->packetCursor = (s8 *)quad + 0x24;
            if (side != 0) {
                color = effect->shade;
                quad->unk_1C = 0;
                quad->unk_14 = 0;
                quad->unk_0C = color;
                quad->unk_04 = color;
                center_x = (u16) screen.z;
                quad->unk_20 = max_xy;
                quad->unk_18 = max_xy;
                quad->unk_10 = center_x;
                quad->unk_08 = center_x;
            } else {
                quad->unk_0C = 0;
                quad->unk_04 = 0;
                color = effect->shade;
                quad->unk_1C = color;
                quad->unk_14 = color;
                center_x = (u16) screen.z;
                quad->unk_10 = (u16) min_xy;
                quad->unk_08 = min_xy;
                quad->unk_20 = center_x;
                quad->unk_18 = center_x;
            }
            SetPolyG4(quad);
            SetSemiTrans(quad, 1);
            quad->unk_1A = 0;
            quad->unk_0A = 0;
            quad->unk_22 = bottom_y;
            quad->unk_12 = bottom_y;
            coord_bits = (u32)gw->draw_buffer;
            color = quad->unk_00;
            link = ot_offset + coord_bits;
            link = ((GpuContext *)link)->orderTag[16];
            color &= 0xFF000000;
            link &= address_mask;
            color |= link;
            quad->unk_00 = color;
            side--;
            merged = (s32)gw->draw_buffer;
            ot_entry_address = ot_offset + merged;
            color = ((GpuContext *)ot_entry_address)->orderTag[16];
            color &= 0xFF000000;
            link = (s32)quad;
            link &= address_mask;
            color |= link;
            ((GpuContext *)ot_entry_address)->orderTag[16] = color;
        } while (side >= 0);
        draw_mode = gw->draw_buffer->packetCursor;
        gw->draw_buffer->packetCursor = (s8 *)draw_mode + 0xC;
        SetDrawMode(draw_mode, 0, 0, GetTPage(0, 1, 0, 0) & 0xFFFF, 0);
        mode_ot_offset = depth * 4;
        link = GPU_TAG_LINK(((GpuContext *)(mode_ot_offset + (long)gw->draw_buffer))->orderTag[16], address_mask);
        GPU_SET_TAG_LINK(*draw_mode, link, address_mask);
        ot_entry_address = mode_ot_offset + (s32)gw->draw_buffer;
        entry = (GpuContext *)ot_entry_address;
        GPU_SET_TAG_LINK(entry->orderTag[16], (unsigned long)draw_mode, address_mask);
    }
    next_node = NODE_HEADER(object)->chain_next;
    if (next_node != 0) {
        object = NODE_BODY(next_node);
        goto draw_object;
    }
    return 0;
}
