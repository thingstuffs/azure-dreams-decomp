#include "sdk/libc.h"
#include "dungeon/effect/shaded_quad_scratch.h"
/* Death effect projection, motion, fading, and object creation. */
#include "shared/object_node.h"
#include "dungeon/monster/death.h"
#include "modules/dungeon_ovl_be1084.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"

/* Projects linked effect positions and queues their colored pixel and drawing-mode packets by depth. */
s32 build_projected_tile_packets(u8 *item_data, u16 *coords)
{
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    void **globals = ((void * *)(&g_game_work));
    GpuContext *render_state = globals[0];
    TILE_1 *first_packet = render_state->packetCursor;
    TILE_1 *packet;
    s32 ot_index;
    u32 address_mask = 0x00FFFFFF;
    u32 length_mask = 0xFF000000;

    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = first_packet;
    for (;;) {
        scratch->position.vx = coords[1];
        packet = scratch->packet_cursor;
        scratch->position.vy = coords[3];
        scratch->position.vz = coords[5];

        scratch->packet_cursor = packet + 1;
        ot_index = RotTransPers(&scratch->position, (s32 *)&packet->x0,
                                 &scratch->depth_cue, &scratch->gte_flag);
        scratch->ot_index = ot_index;

        if ((u32)ot_index < 480U) {
            u16 tpage;
            DR_MODE *mode_packet;
            u8 r;
            u8 g;
            u8 b;

            /* BYTES: The tile color and command are loaded and stored together. Copying the individual members uses four byte loads and stores. */
            *(u32 *)&packet->r0 = *(u32 *)(item_data + 8);
            ((GpuLinkTag *)&packet->tag)->len = 2;
            r = packet->r0;
            g = packet->g0;
            b = packet->b0;
            packet->r0 = r;
            packet->g0 = g;
            packet->b0 = b;
            packet->code = 106;

            packet->tag = (packet->tag & length_mask) |
                          (scratch->ordering_table[scratch->ot_index] & address_mask);
            scratch->ordering_table[scratch->ot_index] =
                                    (scratch->ordering_table[scratch->ot_index] & length_mask) |
                                    ((u32)packet & address_mask);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            tpage = (u16)GetTPage(0, 1, 0, 0);
            SetDrawMode(mode_packet, 0, 0, tpage, 0);

            mode_packet->tag = (mode_packet->tag & length_mask) |
                          (scratch->ordering_table[scratch->ot_index] & address_mask);
            mode_packet = (DR_MODE *)((u32)mode_packet & address_mask);
            scratch->ordering_table[scratch->ot_index] =
                                    (scratch->ordering_table[scratch->ot_index] & length_mask) |
                                    (u32)mode_packet;
        }

        {
            u8 *next_node = *(u8 **)(item_data - 8);

            if (next_node == 0)
                break;
            item_data = next_node + 0x20;
            coords = (u16 *)*(u8 **)(next_node + 8);
        }
    }

    ((GpuContext *)globals[0])->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Accelerates the effect toward its target, fades its color, and expires it near the target or on timeout. */
void advance_effect_toward_target(ParentReturnEffectBody *effect, ObjectPosition *position) {
    s16 fade_level;
    s32 scaled_red;
    s32 scaled_green;
    s32 x_distance;
    s32 y_distance;
    s32 scaled_blue;

    position->x.v = (s32) (position->x.v
        + effect->velocity_x);
    position->y.v = (s32) (position->y.v
        + effect->velocity_y);
    position->z.v = (s32) (position->z.v + effect->velocity_z);
    effect->velocity_x = (s32) (effect->velocity_x + effect->acceleration_x);
    effect->velocity_y = (s32) (effect->velocity_y + effect->acceleration_y);
    effect->velocity_z = (s32) (effect->velocity_z + effect->acceleration_z);
    x_distance = abs(effect->target_x - position->x.w.i);
    if (x_distance < 0x10) {
        y_distance = abs(effect->target_y - position->y.w.i);
        if (y_distance < 0x10) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
        }
    }
    scaled_red = effect->base_color.channels.red * effect->fade_level;
    effect->color.channels.red = (s8) (scaled_red / 256);
    scaled_green = effect->base_color.channels.green * effect->fade_level;
    effect->color.channels.green = (s8) (scaled_green / 256);
    scaled_blue = effect->base_color.channels.blue * effect->fade_level;
    effect->color.channels.blue = (s8) (scaled_blue / 256);
    fade_level = (u16) effect->fade_level - 8;
    effect->fade_level = fade_level;
    effect->output_color = (s32) effect->color.packed;
    if ((fade_level << 0x10) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}

/* Moves the effect with halved velocity each frame, fades its color, and removes it when its timer
 * expires. */
void advance_damped_motion_and_fade_effect(FadeEffect *effect,ObjectPosition *motion) {
 s32 red,green,blue;
 s16 remaining;
 motion->x.v+=motion->velocity_x.v;
 motion->y.v+=motion->velocity_y.v;
 motion->z.v+=motion->velocity_z.v;
 motion->velocity_x.v/=2;
 motion->velocity_y.v/=2;
 motion->velocity_z.v/=2;
 red=effect->base_color.c.r*effect->remaining;
 effect->current.color.red=red/effect->total;
 green=effect->base_color.c.g*effect->remaining;
 effect->current.color.green=green/effect->total;
 blue=effect->base_color.c.b*effect->remaining;
 effect->current.color.blue=blue/effect->total;
 remaining=effect->remaining-1;
 effect->remaining=remaining;
 effect->output=effect->current.packed;
 if(remaining<=0) {
  NODE_HEADER(effect)->flags|=NODE_REMOVE;
  object_flag_block.flags|=OBJECT_REMOVE_PENDING;
 }
}

/* Creates a timed point effect offset from its owner with motion that converges toward the source
 * position. */
void create_parent_return_effect(
    ObjectNodeHeader *parent_obj, s16 effect_param, s32 initial_value, s16 duration,
    s16 offset_x, s16 offset_y, s16 offset_z)
{
    ObjectNodeHeader *parent = parent_obj;
    ObjectNodeHeader *effect;
    ParentReturnEffectBody *effect_data;
    s32 step_x;
    s32 step_y;
    s32 step_z;
    s32 rounded_step_x;
    s32 rounded_step_z;

    effect = allocate_list_node(0x211, parent);
    if (effect != 0) {
        effect->update_callback = advance_effect_toward_target;

        effect->position->x.w.i =
            parent->position->x.w.i + offset_x;
        effect->position->y.w.i =
            parent->position->y.w.i + offset_y;
        effect->position->z.w.i =
            parent->position->z.w.i + offset_z - 100;

        effect_data = NODE_BODY(effect);
        effect_data->target_x = parent->position->x.w.i;
        effect_data->target_y = parent->position->y.w.i;
        effect_data->target_z = parent->position->z.w.i;

        step_x = -(offset_x << 16) / (duration / 8);
        effect_data->velocity_x = step_x / 2;
        step_y = -(offset_y << 16) / (duration / 8);
        effect_data->velocity_y = step_y / 2;
        step_z = -(offset_z << 16) / (duration / 8);
        effect_data->velocity_z = step_z / 2;

        rounded_step_x = -(offset_x << 16) / (duration / 8);
        if (rounded_step_x < 0) {
            rounded_step_x += 3;
        }
        effect_data->acceleration_x = rounded_step_x >> 2;

        rounded_step_z = step_y;
        if (rounded_step_z < 0) {
            rounded_step_z += 3;
        }
        effect_data->acceleration_y = rounded_step_z >> 2;

        rounded_step_z = step_z;
        effect_data->acceleration_z = (rounded_step_z / 4);

        effect_data->unk_14 = effect_param;
        effect_data->fade_level = duration;
        register_node(effect, build_projected_tile_packets);
        rounded_step_x = initial_value;
        effect_data->base_color.packed = rounded_step_x;
        effect_data->output_color = initial_value;
    }

}

/* Creates a short-lived colored point effect offset from its owner with randomized velocity. */
void spawn_parent_offset_random_motion_effect(ObjectNodeHeader *parent_arg, register s16 effect_param_arg, register s32 state_value_arg,
    register s32 unused_arg, register s32 offset_x_arg, register s32 offset_y_arg, register s32 offset_z_arg) {
    register ObjectNodeHeader *parent = parent_arg;
    register s16 effect_param = effect_param_arg;
    register s32 state_value = state_value_arg;
    register s32 offset_x = offset_x_arg;
    register s32 offset_y = offset_y_arg;
    register s32 offset_z = offset_z_arg;
    S_80BC172C_1 *effect_data;
    ObjectNodeHeader *effect;
    u16 parent_x;

    effect = allocate_list_node(0x211, parent);
    if (effect != NULL) {
        effect->update_callback = advance_damped_motion_and_fade_effect;
        /* BYTES: local/global alloc priority: the loop note adds loop-weighted refs (REG_N_REFS) to a value; unwrap swaps callee-saved registers (ledger/onetrip_loadbearing.jsonl: dungeon/func_80BC172C). */
        do {
            parent_x = parent->position->x.w.i;
            effect->position->x.w.i = (s16) (parent_x + offset_x);
            effect->position->y.w.i =
                (s16) (parent->position->y.w.i + offset_y);
            effect->position->z.w.i =
                (s16) ((parent->position->z.w.i + offset_z) - 0x64);
        } while (0);
        effect->sprite->depth_bias = 6;
        effect->position->velocity_x.v = (((rand() & 0x7FFF) - 0x4000) << 7);
        effect->position->velocity_y.v = (((rand() & 0x7FFF) - 0x4000) << 7);
        effect_data = NODE_BODY(effect);
        effect->position->velocity_z.v = (((rand() & 0x7FFF) - 0x4000) << 7);
        effect_data->unk_14 = effect_param;
        effect_data->unk_32 = 5;
        effect_data->unk_34 = 5;
        register_node(effect, build_projected_tile_packets);
        ((S_80BC172C_0 *)effect)->unk_20 = state_value;
        effect_data->unk_08 = state_value;
    }
}

/* Shrinks and rotates the effect, updates its color and projected depth, and removes it when its timer
 * expires. */
void update_shrinking_fading_death_effect(DeathShrinkFadeBody *effect_arg, ObjectPosition *position, SpriteFrameState *sprite)
{
    DeathShrinkFadeBody *effect = effect_arg;
    DepthProjectionWork projection;
    s16 ticks_left;

    sprite->scale_x -= 500;
    sprite->scale_y -= 500;
    sprite->angle_z += 400;

    sprite->color.c.r =
        effect->base_red *
        (effect->duration - effect->ticks_left) /
        effect->duration;
    sprite->color.c.g =
        effect->base_green *
        (effect->duration - effect->ticks_left) /
        effect->duration;
    sprite->color.c.b =
        effect->base_blue *
        (effect->duration - effect->ticks_left) /
        effect->duration;

    projection.position.vx = position->x.w.i;
    projection.position.vy = position->y.w.i;
    projection.position.vz = position->z.w.i;
    sprite->depth_bias =
        RotTransPers(&projection.position, &projection.screen_xy, &projection.depth_cue, &projection.gte_flag) - 8;

    ticks_left = effect->ticks_left - 1;
    effect->ticks_left = ticks_left;
    if ((ticks_left << 16) <= 0) {
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
