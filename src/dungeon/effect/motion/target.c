/* Target-following sprite motion, timed texture changes, and jittered strip rendering. */
#include "engine/graphics/sprite_animation.h"
#include "shared/gpu_packets.h"
#include "dungeon/effect/motion/target.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/effect/motion.h"


#include "shared/sprite_frame_state.h"/* Eases a sprite toward its moving target, advances its animation, and removes it after brightening. */
void move_effect_toward_target(Rec_func_800249DC_arg0 *motion, ObjectPosition *position, SpriteFrameState *visual) {
    s32 current_x;
    s32 current_y;
    s32 current_z;
    s32 delta;
    u16 ticks_left;
    Row_818E71DC_S_800249DC_1 *owner;

    owner = motion->unk_00;
    owner->unk_10 =
        (s32)(owner->unk_10 | 0x8000);

    ticks_left = motion->unk_48 - 1;
    motion->unk_48 = ticks_left;
    if ((ticks_left << 16) > 0) {
        motion->unk_1C = (s32)(motion->unk_1C + motion->unk_34);
        motion->unk_20 = (s32)(motion->unk_20 + motion->unk_38);
        motion->unk_24 = (s32)(motion->unk_24 + motion->unk_3C);
    }

    delta = motion->unk_1C;
    current_x = position->x.v;
    delta -= current_x;
    position->x.v =
        (s32)(current_x + (delta / 5));
    delta = motion->unk_20;
    current_y = position->y.v;
    delta -= current_y;
    position->y.v =
        (s32)(current_y + (delta / 5));
    delta = motion->unk_24;
    current_z = position->z.v;
    delta -= current_z;
    position->z.v =
        (s32)(current_z + (delta / 5));

    advance_sprite_animation_and_textures(visual);
    if (visual->flags & 0x6000) {
        visual->frame_index = 0;
        visual->frame_ticks = 0;
    }

    if ((u8)visual->color.c.r >= 0x60U) {
        NODE_HEADER(motion)->flags |= NODE_REMOVE;
        object_flag_block.flags = (s32)(object_flag_block.flags | OBJECT_REMOVE_PENDING);
        return;
    }

    visual->color.word += 0xC0C0C;
}

/* Grows a timed effect for four updates, cycles texture coordinates, and marks it for removal after 15
   ticks. */
void advance_effect_state_and_frame(DirectionalActorEffectBody *effect)
{
    s32 state;
    u16 timer;
    u16 counter;
    DirectionalEffectWork *object;

    object = effect->owner;
    object->child_flags |= 0x8000;

    state = (s16)effect->state;
    timer = effect->timer + 1;
    effect->timer = timer;

    switch (state) {
    case 0:
        effect->timer = 0;
        effect->frame = 0;
        effect->texture_v_step = 0x1F;
        effect->texture_u_step = 0x1F;
        effect->state++;
                        /* fallthrough */
    case 1:
        counter = effect->frame + 1;
        effect->frame = counter;
        effect->z_offset = (s16)counter * 0x30;

        if ((s16)effect->frame >= 4) {
            effect->state++;
        }
        break;
    case 2:
        if ((s16)timer >= 0xF) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }

    effect->texture_u = ((effect->timer & 3) << 5) + 0x80;
    effect->texture_v = ((s16)effect->timer >> 2) << 5;
}

/* Projects linked effects as four jittered strips of textured quads and queues them by depth. */
s32 render_linked_jittered_effect_strips(DirectionalActorEffectBody *node_data) {
    for (;;) {
        Row_818E747C_Point3 world_points[5];
        s16 depths[8];
        s16 scratch[8];
        s16 projection_aux[8];
        Row_818E747C_Point2 screen_points[6];
        Row_818E747C_Point2 strip_points[5];
        Row_818E747C_Point2 *screen_base;
        Row_818E747C_Point2 *strip_base;
        Row_818E747C_Point2 *corner;
        Row_818E747C_Point2 *jitter_corner;
        Row_818E747C_Point2 *jitter_point;
        Row_818E747C_Point2 *segment_start;
        DirectionalActorEffectBody *node;
        GameWork *global_base;
        s32 corner_index;
        s32 segment_index;
        s32 step;
        s32 depth_bucket;
        u32 address_mask;
        Row_818E747C_Point3 *world_base;
        s32 corner_offset;
        ObjectNodeHeader *next_node;

        node = node_data;
        global_base = &g_game_work;
        world_base = world_points;
        screen_base = screen_points;
        strip_base = strip_points;

        world_points[4].x = (s16)(node->x + 0x20);
        world_points[4].y = (s16)(node->y + 0x20);
        world_points[4].z = node->z;
        for (corner_index = 3; corner_index >= 0; corner_index--) {
            world_base[corner_index].x = (s16)(node->x +
                                    ((corner_index >> 1) << 6));
            world_base[corner_index].y = (s16)(node->y +
                                    ((corner_index % 2) << 6));
        world_base[corner_index].z = (node->z +
                                    node->z_offset);
        }
        func_80065770(world_points, screen_points, depths, scratch, projection_aux, 5);

        strip_points[0] = screen_points[4];
        address_mask = 0x00FFFFFF;
        corner_offset = 12;
        corner = &screen_base[3];

        for (corner_index = 3; corner_index >= 0; corner_index--) {
            depth_bucket = ((s32)depths[4] + depths[corner_index]) >> 3;
            if ((u32)depth_bucket < 0x1E0U) {
                Row_818E747C_Point2 *segment_end;

                step = ((s32)corner->y - screen_points[4].y) >> 2;
                if (step == 0) {
                    step = 1;
                }
                segment_index = 4;
                jitter_corner = corner;
                jitter_point = &strip_base[4];
                {
                    s32 row_offset = step << 2;

                    do {
                        s32 x_jitter;
                        u32 half_step;
                        s16 corner_x;

                        jitter_point->y = (s16)((u16)screen_points[4].y +
                                                row_offset);
                        x_jitter = rand() % step;
                        segment_index--;
                        row_offset -= step;
                        half_step = jitter_corner->x;
                        corner_x = half_step;
                        half_step = step >> 1;
                        jitter_point->x = (s16)(corner_x +
                                                x_jitter - half_step);
                        jitter_point--;
                    } while (segment_index > 0);
                }

                segment_index = 3;
                segment_start = &strip_base[3];
                {
                    s32 screen_offset = corner_offset;
                    for (; segment_index >= 0; segment_index--) {
                        s16 vertex_y;
                        s16 tex_coord;
                        s32 next_index;
                        POLY_FT4 *primitive;
                        u32 primitive_color;

                        {
                            GpuContext *context = global_base->draw_buffer;
                            primitive = context->packetCursor;
                            /* Each 0x28-byte FT4 occupies a 0x34-byte reservation here. */
                            context->packetCursor = (u8 *)primitive + 0x34;
                        }
                        primitive_color = 0x00808080;
                        *(u32 *)&primitive->r0 = primitive_color;
                        SetPolyFT4(primitive);
                        SetSemiTrans(primitive, 1);
                        primitive->tpage =
                            GetTPage(0, 1, 0x2C0, 0x100);
                        primitive->clut = GetClut(0xA0, 0x1F7);

                        vertex_y = segment_start->y;
                        primitive->y2 = (u16)vertex_y;
                        primitive->y0 = (u16)vertex_y;
                        next_index = segment_index + 1;
                        segment_end = &strip_base[next_index];
                        vertex_y = segment_end->y;
                        primitive->y3 = (u16)vertex_y;
                        primitive->y1 = (u16)vertex_y;

                        step = ((s32)((Row_818E747C_Point2 *)((u8 *)screen_base + screen_offset))->y -
                                      (s32)screen_points[4].y) >> 4;
                        if (step == 0) {
                            step = 1;
                        }
                        primitive->x0 =
                            (u16)(segment_start->x - step);
                        primitive->x1 =
                            (u16)(segment_end->x - step);
                        primitive->x2 =
                            (s16)(primitive->x0 + step);
                        primitive->x3 =
                            (s16)(primitive->x1 + step);

                        tex_coord = (u8)node->texture_u;
                        primitive->u2 = (u8)tex_coord;
                        primitive->u0 = (u8)tex_coord;
                        tex_coord = (s16)(tex_coord + (u8)node->texture_u_step);
                        primitive->u3 = (s8)tex_coord;
                        primitive->u1 = (s8)tex_coord;
                        tex_coord = (u8)node->texture_v;
                        primitive->v1 = (u8)tex_coord;
                        primitive->v0 = (u8)tex_coord;
                        tex_coord = (s16)(tex_coord + (u8)node->texture_v_step);
                        primitive->v3 = (s8)tex_coord;
                        primitive->v2 = (s8)tex_coord;

                        {
                            GpuContext *context = global_base->draw_buffer;
                            primitive->tag =
                                (primitive->tag & 0xFF000000) |
                                ((context->orderTag + depth_bucket)[GPU_ORDER_DEPTH_BASE] &
                                 address_mask);
                        }
                        segment_start--;
                        {
                            GpuContext *context = global_base->draw_buffer;
                            (context->orderTag + depth_bucket)[GPU_ORDER_DEPTH_BASE] = (u32)(
                                ((context->orderTag + depth_bucket)[GPU_ORDER_DEPTH_BASE] &
                                 0xFF000000) |
                                ((u32)primitive & address_mask));
                        }
                    }
                }
            }
            corner--;
            corner_offset -= 4;
        }

        next_node = NODE_HEADER(node_data)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        node_data = NODE_BODY(next_node);
    }
}

/* Copies one of six table pairs into the linked record's scale fields, defaulting to pair zero. */
void select_target_sprite_scale(ActorRecord *record_field, s32 pair_index) {
    u16 value_pairs[12];
    s32 shifted_index;
    SpriteFrameState *linked_record;
    Row_818E786C_S_8002506C_2 *pair;

    __builtin_memcpy(value_pairs, target_sprite_scale_pairs, 24);
    if ((u32)(pair_index & 0xFFFF) >= 6U) {
        pair_index = 0;
    }
    shifted_index = pair_index << 0x10;
    pair = (u8 *)value_pairs + (shifted_index >> 0xE);
    linked_record = NODE_HEADER(record_field)->sprite;
    linked_record->scale_x = (u16)pair->unk_00;
    linked_record->scale_y = (u16)pair->unk_02;
}
