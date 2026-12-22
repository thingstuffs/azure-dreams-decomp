#include "engine/scene.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect/mesh.h"
#include "shared/vec3s.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/actor_linked_particle.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "shared/object_node.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/node/allocation.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/system.h"
#include "slus.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "engine/menu.h"

#include "sdk/rand.h"
#include "sdk/libgpu_packets.h"
struct ObjectPosition;
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "shared/monster_ids.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/effect/screen/timed_tile_effect.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "dungeon/item/familiar_restore_sprite_data.h"
#include "shared/game_work.h"
#include "dungeon/menu.h"
#include "slus/menu_effect_sprite_entries.h"
#include "dungeon/player.h"
#include "dungeon/effect.h"
#include "dungeon/item.h"
#include "dungeon/item/position.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "shared/dungeon_status.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity_objects.h"
#include "shared/entity_height_offsets.h"
#include "shared/def_table.h"
#include "shared/dir_step.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "engine/node.h"

extern void SetDrawArea(void *, void *);
extern void AddPrim(void *, void *, ...);
typedef StripScreenPoint Position;

/* Draw at the rectangle center and optionally emit a filled rectangle. */
void draw_textured_ellipse(void *draw_value, GpuRect *rect, u16 fill_rect, u16 draw_mode) {
    GpuContext *initial_state;
    GpuContext *active_state;
    GpuContext **state_slot = &g_game_work.draw_buffer;
    u32 *draw_list;
    u8 *command_cursor;
    EllipseFillPacket *fill_packet;
    Position center;
    s32 center_y;
    s32 packet_y;
    s16 offset_y;

    initial_state = g_game_work.draw_buffer;
    offset_y = initial_state != upper_draw_context ? 1 : 0;
    draw_list = &initial_state->orderTag[528];
    command_cursor = initial_state->packetCursor; initial_state->packetCursor += 0xC;
    SetDrawArea(command_cursor, &g_game_work.draw_buffer->draw.clip);
    AddPrim(draw_list, command_cursor);

    center.x = rect->x + ((s16)rect->data.half.z >> 1);
    center_y = (s32)rect->y + ((s16)rect->data.half.w >> 1);
    if (offset_y) {
        center_y -= 0xE0;
    }
    center.y = center_y;
    draw_textured_ellipse_segments(&center, draw_value, draw_list, draw_mode & 0xFFFF);

    if ((fill_rect & 0xFFFF) != 0) {
        active_state = g_game_work.draw_buffer;
        fill_packet = active_state->packetCursor;
        active_state->packetCursor = fill_packet + 1;
        fill_packet->command = 0x60000000;
        fill_packet->type = 3;
        fill_packet->x = rect->x;
        packet_y = rect->y;
        if (offset_y) {
            packet_y -= 0xE0;
        }
        fill_packet->y = packet_y;
        fill_packet->wordC = rect->data.word4;
        AddPrim(draw_list, fill_packet);
    }

    active_state = *state_slot;
    command_cursor = active_state->packetCursor; active_state->packetCursor += 0xC;
    SetDrawArea(command_cursor, rect);
    AddPrim(draw_list, command_cursor);
}

typedef struct
{
    u8 pad0[8];
    s32 tex_u;
    s32 tex_v;
    s32 tex_w;
    s32 tex_h;
    u8 pad18[0x58];
    s32 prev;
    u16 prev_z;
    u16 pad76;
    /* UNION: draw_textured_ellipse_segments sets cur.v.x and cur.v.y in its scratchpad and copies cur.xy to
     * prev there. */
    union { s32 xy; struct { u16 x; u16 y; } v; } cur;
    u16 cur_z;
}
EllipseWork;
extern s32 rsin(s32, ...);
extern s32 rcos(s32, ...);
extern void AddPrim(void *, void *, ...);
extern void SetPolyGT4(void *);
/* Emit textured ellipse segments around the given position. */
void draw_textured_ellipse_segments(struct StripScreenPoint *position, DungeonParameters *parameters, s32 draw_order, s32 blend_mode)
{
    EllipseWork *work;
    POLY_GT4 *quad;
    s32 segment;
    s32 blend;
    GameWork *state = &g_game_work;
    s32 texture_page;

    quad = state->draw_buffer->packetCursor;
    work = (EllipseWork *)0x1F800000;
    work->prev_z = 0;
    work->cur_z = 0;
    work->cur.v.x = position->x + parameters->x2;
    work->cur.v.y = position->y;
    work->tex_u = parameters->x0;
    work->tex_v = parameters->y0;
    work->tex_w = parameters->x1;
    work->tex_h = parameters->y1;
    for (segment = 0; segment < parameters->count;) {
        work->prev = work->cur.xy;
        quad->u0 = quad->u1 = work->tex_u + (work->tex_w >> 1);
        quad->v0 = quad->v1 = work->tex_v + (work->tex_h >> 1);
        quad->u3 = quad->u0 + ((work->tex_w * rcos(segment * 0x1000 / parameters->count)) >> 13);
        quad->v3 = quad->v0 + ((work->tex_h * rsin(segment * 0x1000 / parameters->count)) >> 13);
        segment++;
        work->cur.v.x = position->x + ((parameters->x2 * rcos(segment * 0x1000 / parameters->count)) >> 12);
        work->cur.v.y = position->y + ((parameters->y2 * rsin(segment * 0x1000 / parameters->count)) >> 12);
        *(s32 *)&quad->x0 = *(s32 *)&quad->x1 = *(s32 *)position;
        *(s32 *)&quad->x2 = work->cur.xy;
        *(s32 *)&quad->x3 = work->prev;
        quad->u2 = quad->u0 + ((work->tex_w * rcos(segment * 0x1000 / parameters->count)) >> 13);
        quad->v2 = quad->v0 + ((work->tex_h * rsin(segment * 0x1000 / parameters->count)) >> 13);
        quad->clut = parameters->texture;
        blend = blend_mode & 0xFFFF;
        texture_page = parameters->flags;
        quad->tpage = texture_page;
        if (blend != 0) {
            quad->tpage = (texture_page & 0xFF9F) | ((blend - 1) << 5);
        }
        *(s32 *)&quad->r0 = parameters->center_color.word;
        *(s32 *)&quad->r1 = parameters->center_color.word;
        *(s32 *)&quad->r2 = parameters->outer_color.word;
        *(s32 *)&quad->r3 = parameters->outer_color.word;
        SetPolyGT4(quad);
        if (blend != 0) {
            quad->code |= 2;
        }
        AddPrim(draw_order, quad);
        quad++;
    }
    state->draw_buffer->packetCursor = quad;
}

/* Follows the source position, then moves along an arc to the target and marks completion. */
void update_arcing_effect(ArcingEffectBody *motion, ObjectPosition *coords, SpriteFrameState *sprite) {
    SVECTOR delta;
    s32 target_pos[3];
    FuncInput current_pos;
    SpriteFrameState *source;
    ObjectPosition *anchor;
    s32 object_flags;
    s32 start_x;
    s32 start_y;
    s32 start_z;

    switch (motion->phase) {
    case 0:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
        sprite->scale_x = sprite->scale_y = 0x1000;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(NODE_HEADER(motion), project_sprite_chain);
        motion->phase++;
        /* fallthrough */
    case 1:
        source = motion->source_node->sprite;
        if ((source->flags & SPRITE_OFFSCREEN) ||
            resolve_record_orientation_or_fallback(source->source, source, &delta, 0) != NULL) {
            anchor = motion->source_node->position;
            coords->x.w.i = anchor->x.w.i;
            coords->y.w.i = anchor->y.w.i;
            coords->z.w.i = anchor->z.w.i;
            if (!(source->flags & SPRITE_OFFSCREEN)) {
                coords->x.w.i += delta.vx;
                coords->y.w.i += delta.vy;
                coords->z.w.i += delta.vz;
            } else {
                coords->z.w.i -= 0x20;
            }
        }
        if (*motion->launch_flags & 0x80) {
            motion->arc_steps = 9;
            motion->phase++;
        }
        break;
    case 2:
        anchor = motion->target_node->position;
        start_x = coords->x.w.i;
        start_y = coords->y.w.i;
        start_z = coords->z.w.i;
        target_pos[0] = anchor->x.v;
        target_pos[1] = anchor->y.v;
        target_pos[2] = (motion->target_height - 0x50) << 16;
        if (resolve_record_orientation_or_fallback(actor_direction_sprites[VIEW_DIRECTION(primary_actor_record->facing)],
                                                   motion->target_node->sprite, &delta, 0) != NULL) {
            target_pos[0] += delta.vx << 16;
            target_pos[1] += delta.vy << 16;
            target_pos[2] += delta.vz << 16;
        }
        coords->x.v += (target_pos[0] - coords->x.v) / motion->arc_steps;
        coords->y.v += (target_pos[1] - coords->y.v) / motion->arc_steps;
        coords->z.v += (target_pos[2] - coords->z.v) / motion->arc_steps - (rsin(motion->arc_steps * 170) << 7);
        current_pos.x = coords->x.w.i;
        current_pos.y = coords->y.w.i;
        current_pos.z = coords->z.w.i;
        create_attenuating_moving_effect(&NODE_HEADER(motion)->next, start_x, start_y, start_z, &current_pos,
                      motion->trail_source, 4, 0x1000, 1);
        if (--motion->arc_steps > 0) {
            break;
        }
        coords->x.v = target_pos[0];
        coords->y.v = target_pos[1];
        coords->z.v = target_pos[2];
        spawn_blinking_sprite_flash(coords->x.w.i, coords->y.w.i, coords->z.w.i);
        NODE_HEADER(motion)->flags |= NODE_REMOVE;
        object_flags = object_flag_block.flags;
        motion->phase++;
        object_flag_block.flags = object_flags | OBJECT_REMOVE_PENDING;
        return;
    }
    motion->unk_28++;
}

/* Create an object with default child and tail data when none are supplied. */
void create_timed_model_effect(ObjectNodeHeader *owner, u16 *launch_flags, SpritePartCommand *child_data, SpritePartCommand *tail_data)
{
    s32 kind;
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    ObjectNodeHeader *descriptor;
    ArcingEffectBody *motion;
    ActorRecord *header;

    kind = 0x12;
    object = allocate_list_node(kind, &scene_object_list_anchor.next);
    if (object != 0) {
        sprite = object->sprite;
        object->update_callback = update_arcing_effect;

        if (child_data != 0) {
            sprite->source = child_data;
        } else {
            sprite->source = arcing_effect_default_commands;
        }

        sprite->tpage_abr = 0x60;
        motion = NODE_BODY(object);

        if (tail_data != 0) {
            motion->trail_source = tail_data;
        } else {
            u8 *fallback;

            fallback = (u8 *)((unsigned long)&shared_effect_ellipse_parameters - 0x3C);
            motion->trail_source = (SpritePartCommand *)fallback;
        }
        descriptor = &scene_object_list_anchor;
        header = primary_actor_record;
        motion->source_node = owner;
        motion->target_node = descriptor;
        motion->target_height = header->ground_height;
        motion->launch_flags = launch_flags;
    }
}

/* Count down the effect, alternating its shade until marking it finished. */
void update_blinking_sprite_flash(BlinkingFlashBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 ticks_left;

    ticks_left = body->ticks_left - 1;
    body->ticks_left = (u16) ticks_left;
    if (((s16)ticks_left) <= 0) {
        NODE_MARK_REMOVE(body);
        return;
    }
    if (ticks_left & 1) {
        s8 shade = (s8) ((((ticks_left << 16) >> 16) << 3) | 0x20);
        sprite->color.c.r = shade;
        sprite->color.c.b = shade;
        sprite->color.c.g = shade;
        return;
    }
    sprite->color.word = 0x00101010;
}



/* Create and initialize an effect at the given position. */
void spawn_blinking_sprite_flash(s32 x, s32 y, s32 z) {
    ObjectNodeHeader *effect;
    BlinkingFlashBody *flash;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    effect = allocate_flagged_object_node(0x212);
    if (effect != NULL) {
        effect->update_callback = update_blinking_sprite_flash;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        sprite = effect->sprite;
        sprite->source = &visual_object_sprite_data;
        sprite->scale_x = sprite->scale_y = 0x800;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        flash = NODE_BODY(effect);
        flash->ticks_left = 6;
    }
}

/* Attenuates an effect and sets object and global flags when its byte level reaches zero. */
void attenuate_effect_scale_and_brightness(AttenuatingTrailBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 magnitude;
    u8 level;
    ObjectFlagBlock *state_flags = &object_flag_block;

    magnitude = sprite->scale_y;
    magnitude = magnitude - ((magnitude * body->decay_rate) / 24);
    sprite->scale_x = sprite->scale_y = magnitude;
    level = sprite->color.c.b - (body->decay_rate * 8);
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = level;
    if (!(level & 0xFF)) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        state_flags->flags |= OBJECT_REMOVE_PENDING;
    }
}



/* Allocate and initialize a type-0x12 object with child and metadata values. */
void create_attenuating_moving_effect(ObjectNodeHeader **alloc_arg, s32 child_x, s32 child_y, s32 child_z,
                   FuncInput *input, SpritePartCommand *trail_source, s16 step_count, s32 range_value, s16 object_tag) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    AttenuatingTrailBody *trail;
    ObjectPosition *child;
    u16 input_z;
    s32 signed_count;

    object = allocate_list_node(0x12, alloc_arg);
    if (object != NULL) {
        object->update_callback = attenuate_effect_scale_and_brightness;
        register_node(object, draw_linked_segment_aligned_quads);
        child = object->position;
        child->x.w.i = input->x;
        child->y.w.i = input->y;
        input_z = input->z;
        child->velocity_x.w.i = child_x;
        child->velocity_y.w.i = child_y;
        child->velocity_z.w.i = child_z;
        child->z.w.i = input_z;
        sprite = object->sprite;
        sprite->source = trail_source;
        sprite->scale_x = sprite->scale_y = range_value;
        sprite->color.word = 0x808080;
        signed_count = (s16)step_count;
        if (signed_count != 0) {
            sprite->tpage_abr = (signed_count - 1) << 5;
            sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        }
        trail = NODE_BODY(object);
        trail->decay_rate = object_tag;
    }
}

extern void AddPrim(void *, void *, ...);
extern void SetDrawArea(void *, void *);
/* Queue a clipped sprite with an optional black background, adjusting Y for the active buffer. */
void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags)
{
    GpuContext **context_slot;
    Position draw_pos;
    Position *origin = screen_pos;
    GpuRect *bounds = clip_rect;
    GpuContext *context;
    void *draw_context;
    u32 *ordering_table;
    DR_AREA *area_packet;
    u16 saved_clear_bg;
    s16 shift_y;
    s32 y;

    context = g_game_work.draw_buffer;
    saved_clear_bg = clear_bg;
    shift_y = context != upper_draw_context;
    area_packet = context->packetCursor;
    ordering_table = &context->orderTag[528];
    context->packetCursor = area_packet + 1;
    draw_context = g_game_work.draw_buffer;
    SetDrawArea(area_packet, draw_context);
    AddPrim(ordering_table, area_packet);

    draw_pos.x = origin->x;
    y = origin->y;

    if (shift_y) {
        y -= 0xE0;
    }
    context_slot = &g_game_work.draw_buffer;
    draw_pos.y = y;
    draw_transformed_sprite_parts(&draw_pos, sprite, (unsigned long)ordering_table, draw_flags);

    if ((u16)saved_clear_bg != 0) {
        EllipseFillPacket *clear_packet;

        context = *context_slot;
        clear_packet = context->packetCursor;
        context->packetCursor = clear_packet + 1;
        clear_packet->command = 0x60000000;
        clear_packet->type = 3;
        clear_packet->x = bounds->x;
        y = bounds->y;
        if (shift_y) {
            y -= 0xE0;
        }
        clear_packet->y = y;
        clear_packet->wordC = bounds->data.word4;
        AddPrim(ordering_table, clear_packet);
    }

    context = *context_slot;
    area_packet = context->packetCursor;
    context->packetCursor = area_packet + 1;
    SetDrawArea(area_packet, clip_rect);
    AddPrim(ordering_table, area_packet);
}


void PushMatrix(void);
extern void TransMatrix(void *, void *, s32, s32);
extern struct MATRIX *ScaleMatrix(void *, void *);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
/* SDK RotTransSV import. */
extern void func_80065320(SVECTOR *, SVECTOR *, s32 *);
extern struct MATRIX *RotMatrix(void *, void *);
extern void AddPrim(void *, void *, ...);
extern void SetPriority(void *, s32, s32);

/* Build transformed textured quads from sprite parts and append them to the draw list. */
void draw_transformed_sprite_parts(void *position, void *context, unsigned long bucket_address, s16 draw_mode)
{
    u16 *input;
    s32 x_2;
    s32 y_2;
    s32 raw_x;
    s32 raw_y;
    s32 x_component;
    s32 end_mode_bits;
    SpritePartCallback callback;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    SpriteFrameState *sprite = NODE_HEADER(context)->sprite;
    ObjectPosition *callback_arg = NODE_HEADER(context)->position;
    GpuContext *root = g_game_work.draw_buffer;
    SpritePartCommand *part = sprite->source;
    GpuContext **global_slot = &g_game_work.draw_buffer;
    SpritePartQuad *packet;
    s32 mode_bits;
    s32 extent;
    u8 edge_byte;
    s32 tex_result;
    s32 y_component;

    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz =
        scratch->vertices[3].vz = 0;
    packet = root->packetCursor;
    mode_bits = draw_mode << 16;
    scratch->ordering_table = (u32 *)bucket_address;
    scratch->sort_depth = 0;
    if (mode_bits != 0) {
        SetPriority(packet, 0, 0);
        AddPrim(scratch->ordering_table, packet);
        packet = (SpritePartQuad *)((u8 *)packet + 12);
    }
    PushMatrix();

    input = position;

    raw_x = input[0];
    scratch->position.vx = raw_x;
    raw_y = input[1];
    x_2 = (s16)raw_x;
    scratch->position.vy = raw_y;
    x_component = sprite->scale_x;
    y_2 = (s16)raw_y;
    scratch->input.vx = x_component;
    y_component = sprite->scale_y;
    x_component = 0x1000;
    scratch->input.vz = x_component;
    scratch->input.vy = y_component;
    x_component = sprite->offset_x;
    scratch->extent_x = x_component;
    x_component = (s16)x_component;
    y_component = sprite->offset_y;
    x_2 += x_component;
    scratch->translation.vx = x_2;
    scratch->translation.vz = 0;
    scratch->extent_y = y_component;
    y_component <<= 16;
    y_component >>= 16;
    y_2 += y_component;
    scratch->translation.vy = y_2;
    TransMatrix(&scratch->matrix_50, &scratch->translation,
                  x_2, y_2);
    RotMatrix(&sprite->angle_x, &scratch->matrix_50);
    ScaleMatrix(&scratch->matrix_50, &scratch->input);
    SetRotMatrix(&scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    scratch->sprite_flags = sprite->flags;

    do {
        scratch = SPRITE_SCRATCH;
        if (!(part->flags & 0x20)) {
            s32 last_vertex_xy;
            s32 vertex_xy;
            s32 u_extent;
            s32 v_extent;
            s32 clut;
            s32 clut_offset;
            s32 page_input;
            s32 page_offset;
            s16 edge_work;
            s32 uv_work;
            s32 uv_work_2;
            u16 right_u;
            s32 left_x;
            s32 bottom_y;
            s32 top_y;
            s32 part_code;
            s32 draw_code;
            s32 draw_flags;
            s32 color_code;
            s32 edge;
            s16 x_edge;
            s16 y_edge;
            scratch->uv_u_start = part->data.texture.u0;
            scratch->uv_v_start = part->data.texture.v0;
            scratch->uv_u_extent = part->data.texture.width;
            scratch->uv_v_extent = part->data.texture.height;

            if (((part->flags ^ scratch->sprite_flags) & 1) != 0) {

                edge_byte = part->offset_x;
                y_component = scratch->extent_x;
                extent = (u16)scratch->uv_u_extent;
                x_edge = (s8)edge_byte;
                x_edge = -x_edge - y_component;
                scratch->vertices[0].vx = scratch->vertices[2].vx = x_edge;
                x_edge -= extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = x_edge;
            } else {

                edge_byte = part->offset_x;
                y_component = scratch->extent_x;
                extent = (u16)scratch->uv_u_extent;
                x_edge = (s8)edge_byte;
                x_edge -= y_component;
                scratch->vertices[0].vx = scratch->vertices[2].vx = x_edge;
                x_edge += extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = x_edge;
            }

            if (((part->flags ^ scratch->sprite_flags) & 2) != 0) {

                edge_byte = part->offset_y;
                y_component = scratch->extent_y;
                extent = (u16)scratch->uv_v_extent;
                y_edge = (s8)edge_byte;
                y_edge = -y_edge - y_component;
                scratch->vertices[0].vy = scratch->vertices[1].vy = y_edge;
                y_edge -= extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = y_edge;
            } else {

                edge_byte = part->offset_y;
                y_component = scratch->extent_y;
                extent = (u16)scratch->uv_v_extent;
                y_edge = (s8)edge_byte;
                y_edge -= y_component;
                scratch->vertices[0].vy = scratch->vertices[1].vy = y_edge;
                y_edge += extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = y_edge;
            }

            func_80065320(&scratch->vertices[0], &scratch->rotated[0], &scratch->gte_flag);
            func_80065320(&scratch->vertices[1], &scratch->rotated[1], &scratch->gte_flag);
            func_80065320(&scratch->vertices[2], &scratch->rotated[2], &scratch->gte_flag);
            func_80065320(&scratch->vertices[3], &scratch->rotated[3], &scratch->gte_flag);

            /* BYTES: Transfer each transformed XY pair as one word. */
            vertex_xy = *(s32 *)&scratch->rotated[0].vx;
            packet->vertex[0].xy = vertex_xy;
            vertex_xy = *(s32 *)&scratch->rotated[1].vx;
            packet->vertex[1].xy = vertex_xy;
            vertex_xy = *(s32 *)&scratch->rotated[2].vx;
            packet->vertex[2].xy = vertex_xy;
#if defined(__mips__)
            /* BYTES: Reuse the incoming address value for the last packed XY word. */
            bucket_address = *(s32 *)&scratch->rotated[3].vx;
            vertex_xy = 9;
            packet->tag.length = vertex_xy;
            packet->vertex[3].xy = bucket_address;
#else
            last_vertex_xy = *(s32 *)&scratch->rotated[3].vx;
            packet->tag.length = 9;
            packet->vertex[3].xy = last_vertex_xy;
#endif

            u_extent = scratch->uv_u_extent;
            y_component = scratch->uv_u_start;
            u_extent -= 1;
            tex_result = u_extent + y_component;
            scratch->uv_u_extent = tex_result;
            if (tex_result & 0x100) {
                u_extent = tex_result - 1;
                scratch->uv_u_extent = u_extent;
            }

            v_extent = scratch->uv_v_extent;
            y_component = scratch->uv_v_start;
            v_extent -= 1;
            tex_result = v_extent + y_component;
            scratch->uv_v_extent = tex_result;
            if (tex_result & 0x100) {
                v_extent = tex_result - 1;
                scratch->uv_v_extent = v_extent;
            }

            scratch->uv_v_extent <<= 8;
            scratch->uv_v_start <<= 8;

            clut_offset = sprite->clut;
            if (clut_offset != 0) {
                if (scratch->sprite_flags & 0x100) {
                    packet->vertex[0].uv.bytes.attr = clut_offset;
                } else {
                    clut = part->clut;
                    packet->vertex[0].uv.bytes.attr = clut_offset + clut;
                }
            } else {
                clut = part->clut;
                packet->vertex[0].uv.bytes.attr = clut;
            }

            packet->vertex[0].uv.pair = scratch->uv_v_start + scratch->uv_u_start;
            packet->vertex[1].uv.pair = scratch->uv_v_start + scratch->uv_u_extent;

            page_offset = sprite->tpage_abr;
            if (page_offset != 0) {
                page_input = part->tpage;
                page_input &= 0xFF9F;
                edge = page_offset + page_input;
            } else {
                edge = part->tpage;
            }
            packet->vertex[1].uv.bytes.attr = edge;

            edge_work = scratch->uv_v_extent;
            uv_work = (u16)scratch->uv_u_start;
            left_x = (s16)packet->vertex[0].xy;
            edge_work |= uv_work;
            packet->vertex[2].uv.pair = edge_work;
            uv_work_2 = (u16)scratch->uv_v_extent;
            right_u = scratch->uv_u_extent;
            edge_work = (s16)packet->vertex[3].xy;
            uv_work_2 |= right_u;
            edge_work = edge_work < left_x;
            packet->vertex[3].uv.pair = uv_work_2;
            if (edge_work != 0) {
                uv_work = packet->vertex[3].uv.bytes.u;
                edge_work = uv_work + 0xFF;
                packet->vertex[3].uv.bytes.u = edge_work;
                packet->vertex[1].uv.bytes.u = uv_work;
            }
            top_y = (packet->vertex[0].xy >> 16);
            bottom_y = (packet->vertex[3].xy >> 16);
            if (bottom_y < top_y) {
                top_y = packet->vertex[3].uv.bytes.v;
                bottom_y = top_y + 0xFF;
                packet->vertex[3].uv.bytes.v = bottom_y;
                packet->vertex[2].uv.bytes.v = top_y;
            }

            part_code = part->code;
            sprite->color.c.code = part_code;
            draw_flags = scratch->sprite_flags;
            draw_code = draw_flags & 8;
            if (draw_code != 0) {
                draw_code = draw_flags & 4;
                if (draw_code == 0) {
                    draw_code = part_code & 0xFD;
                } else {
                    draw_code = part_code | 2;
                }
                sprite->color.c.code = draw_code;
            }

            color_code = sprite->color.word;
            packet->color = color_code;
            AddPrim(scratch->ordering_table, packet);
            packet++;

        } else {
            callback = part->data.callback;
            if (callback != 0) {
                SpritePartQuad *result;
                result = callback(context, callback_arg, sprite, part, packet);
                if ((s32)result > 0) {
                    u32 cached_base = 0x80000000;
                    part = (SpritePartCommand *)((u32)result | cached_base);
                } else {
                    packet = result;
                }
            }
        }

        if ((s8)part++->flags < 0) {
            break;
        }
    } while (1);
    end_mode_bits = draw_mode << 16;
    if (end_mode_bits != 0) {
        SetPriority(packet, 0, 1);
        AddPrim(scratch->ordering_table, packet);
        packet = (SpritePartQuad *)((u8 *)packet + 12);
    }
    PopMatrix();
    (*global_slot)->packetCursor = packet;
}


/* Updates a target marker's position, scale, color, and rotation. */
void update_familiar_selection_marker(FamiliarMarkerWork *state, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *tracked_target_2;
    ActorRecord *target;
    ObjectPosition *target_pos;

    if (state->phase == 0) {
        ActorRecord *tracked_target = *state->target;
        if (tracked_target != 0) {
            if (screen_effect_target[0] != tracked_target) {
                play_sound_if_enabled(0x507);
                state->frames_left = 4;
                screen_effect_target[0] = *state->target;
            }
        } else {
            void *fallback_target;
            u16 phase;
            state->frames_left = 4;
            fallback_target = dungeon_actor_ring_anchor;
            phase = state->phase;
            screen_effect_target[0] = fallback_target;
            state->phase = phase + 1;
        }
        if (sprite->scale_x < 0x1000) {
            u16 next_scale = sprite->scale_y + 0x200;
            sprite->scale_x = sprite->scale_y = next_scale;
            if (next_scale >= 0x1001) {
                sprite->scale_x = sprite->scale_y = 0x1000;
            }
        }
    } else {
        s16 frames_left = state->frames_left;
        if (frames_left != 0) {
            u16 scale = sprite->scale_y;
            u16 next_scale = (u16)((s32)scale - (s32)scale / frames_left);
            sprite->scale_x = sprite->scale_y = next_scale;
        } else {
            sprite->scale_x = sprite->scale_y = 0;
        }
    }

    tracked_target_2 = *state->target;
    if (tracked_target_2 == 0) {
        sprite->color.word = 0x808080;
    } else if (tracked_target_2 == dungeon_actor_ring_anchor->tail.player.familiars[0]) {
        sprite->color.word = 0x101080;
    } else {
        sprite->color.word = 0x801010;
    }
    target = screen_effect_target[0];
    target_pos = NODE_HEADER(target)->position;
    if (state->frames_left != 0) {
        position->x.v = position->x.v + (target_pos->x.v
            - position->x.v) / state->frames_left;
        position->y.v = position->y.v + (target_pos->y.v
            - position->y.v) / state->frames_left;
        position->z.v = position->z.v + (((s32)(target->ground_height
            - position->z.w.i)) << 16) / state->frames_left;
        state->frames_left--;
        if ((s16)state->frames_left == 0) {
            if (state->phase == 0) {
                position->x.w.i = target_pos->x.w.i;
                position->y.w.i = target_pos->y.w.i;
                position->z.w.i = target->ground_height;
            } else {
                NODE_HEADER(state)->flags |= NODE_REMOVE;
                g_dungeon_status.active_actor = 0;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        }
    }
    sprite->angle_z += 0x40;
    advance_sprite_animation_and_textures(sprite);
}

/* Creates and initializes a display object attached to the entity. */
void *create_familiar_selection_marker(ActorRecord **entity_ref) {
    ObjectNodeHeader *object;
    ObjectPosition *transform;
    SpriteFrameState *sprite;
    FamiliarMarkerWork *owner_data;

    object = allocate_list_node(18, &scene_object_list_anchor.next);
    if (object != 0) {
        u32 color;
        u16 flags;

        owner_data = NODE_BODY(object);
        register_node(object, draw_linked_sprites_clipped);
        object->update_callback = update_familiar_selection_marker;

        transform = object->position;
        sprite = object->sprite;
        transform->x.w.i = view_reference_entity.x.w.i;
        transform->y.w.i = view_reference_entity.y.w.i;
        transform->z.w.i = (*entity_ref)->ground_height;
        select_record_entry_and_value(sprite, menu_effect_sprite_entries, 0);

        color = 0x2c808080;
        sprite->scale_x = sprite->scale_y = 256;
        sprite->tpage_abr = 32;
        flags = sprite->flags;
        sprite->color.word = color;
        sprite->depth_bias = 4;
        sprite->flags = flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        owner_data->frames_left = 4;
        owner_data->target = entity_ref;

        g_dungeon_status.active_actor = object;
        select_nearby_target_and_initialize_slot(object, transform, 8, camera_depth_target[0]);
    }

    return object;
}

extern s32 rsin(s32, ...);
extern s32 rcos(s32, ...);

/* Updates entity selection, interpolates its position, and animates the rendered output. */
void update_item_target_marker(ItemTargetMarkerBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    ActorRecord **node;
    ObjectPosition *target_pos_2;
    SpriteFrameState *render;
    GameWork *controls;
    s32 result;
    s32 height_step;
    s32 trig_value;
    u32 input;
    ActorRecord *entity;

    render = sprite;
    controls = &g_game_work;

    node = body->target;
    target_pos_2 = NODE_HEADER(*node)->position;
    if (body->timer != 0) {
        body->target_x.v += (target_pos_2->x.v - body->target_x.v) / body->timer;
        body->target_y.v += (target_pos_2->y.v - body->target_y.v) / body->timer;
        if (body->mode != 2) {
            ActorRecord **height_base;
            s32 current_height;
            trig_value = rsin(body->timer << 8);
            height_base = body->target;
            current_height = body->height.v;
            entity = (*height_base);
            height_step = (target_pos_2->z.v - ((s32)entity_height_offsets[entity->species] << 16) - current_height) / body->timer;
            height_step -= (trig_value * body->timer) << 6;
            body->height.v += height_step;
            if ((*body->target)->flags1C & ACTOR_LIFTED) {
                body->height.w.i -= 0x80;
            }
        } else {
            body->height.v += (((s32)(*body->target)->ground_height << 16) - body->height.v) / body->timer;
        }
    }

    if (--body->timer <= 0) {
        body->target_x.v = target_pos_2->x.v;
        body->target_y.v = target_pos_2->y.v;
        if (body->mode != 2) {
            ActorRecord **height_base;
            s32 target_height;
            u8 species;
            height_base = body->target;
            entity = (*height_base);
            species = entity->species;
            target_height = entity->ground_height;
            target_height -= entity_height_offsets[species];
            if (entity->flags1C & ACTOR_HOVERING) {
                target_height -= 0x40;
            }
            body->height.w.i = target_height;
            if ((*body->target)->flags1C & ACTOR_LIFTED) {
                body->height.w.i = target_height - 0x80;
            }
        } else {
            body->height.w.i = (*body->target)->ground_height;
        }
        body->timer = 0;
    }

    if (body->state == 0) {
        if (body->timer == 0) {
            if ((((u32)controls->pressed_buttons) & PAD_R2) != 0) {
                s32 new_timer;
                ActorRecord *object;
                ActorRecord *left;
                left = dungeon_actor_ring_anchor->tail.player.familiars[0];
                if (is_selectable_menu_target(left)) {
                    if (primary_actor_record->tail.player.familiars[0] != (*body->target)) {
                        new_timer = 8;
                        object = dungeon_actor_ring_anchor;
                        body->timer = new_timer;
                        body->target = &object->tail.player.familiars[0];
                        if (body->mode == 2) {
                            render->color.word = 0x00101080;
                        }
                    }
                }
            }
            if ((((u32)controls->pressed_buttons) & PAD_L2) != 0) {
                s32 new_timer;
                ActorRecord *object;
                ActorRecord *right;
                right = dungeon_actor_ring_anchor->tail.player.familiars[1];
                if (is_selectable_menu_target(right)) {
                    if (primary_actor_record->tail.player.familiars[1] != (*body->target)) {
                        new_timer = 8;
                        object = dungeon_actor_ring_anchor;
                        body->timer = new_timer;
                        body->target = &object->tail.player.familiars[1];
                        if (body->mode == 2) {
                            render->color.word = 0x00801010;
                        }
                    }
                }
            }
        }

        input = ((u32)controls->pressed_buttons);
        if (input & PAD_CIRCLE) {
            u8 *flags_page;
            u16 work_flags;
            u16 *node_flags;

            if (body->mode == 0) {
                g_dungeon_status.activity_counts.parts.pending_action_count--;
            }
            node_flags = &NODE_HEADER(body)->flags;
            work_flags = *node_flags;
            /* BYTES: The shared flag word of the object flag block is reached through the page base; naming it as the flag block member changes the compiled unit. */
            flags_page = (u8 *)0x80080000;
            *node_flags = work_flags | NODE_REMOVE;
            *(u32 *)(flags_page + 0x14A0) |= 0x8000;
            return;
        }
        if (input & PAD_CROSS) {
            body->state = 1;
            if (body->mode == 0) {
                if ((*body->target)->species == 0) {
                    s32 action;
                    s32 amount;
                    ActorRecord *object;
                    result = get_item_slot_number(body->selection_data);
                    action = 0x48;
                    result = (s32)((u32)result << 16);
                    amount = result >> 16;
                    object = dungeon_actor_ring_anchor;
                    append_packed_action_record(object, action, amount, 0);
                } else {
                    s32 amount;
                    ActorRecord *object;
                    result = get_item_slot_number(body->selection_data);
                    amount = (s16)result;
                    object = dungeon_actor_ring_anchor;
                    append_packed_action_record(object, 0x50,
                                  (*body->target) == object->tail.player.familiars[1], amount);
                }
            }
        }
    } else {
        u8 *flags_page;
        u16 work_flags;
        u16 *node_flags;

        if (body->mode == 0) {
            ActorRecord **state_node;
            ActorRecord *target_entity;
            ObjectPosition *target_pos;
            state_node = body->target;
            target_entity = (*state_node);
            target_pos = NODE_HEADER(target_entity)->position;
            select_nearby_target_and_initialize_slot(NODE_HEADER(target_entity), target_pos, 8,
                          camera_depth_target[0]);
            result = dispatch_dungeon_category_action((*body->target), body->selection_data, 0x15, 0);
            if ((s16)result < 0) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        node_flags = &NODE_HEADER(body)->flags;
        work_flags = *node_flags;
        /* BYTES: The shared flag word of the object flag block is reached through the page base; naming it as the flag block member changes the compiled unit. */
        flags_page = (u8 *)0x80080000;
        *node_flags = work_flags | NODE_REMOVE;
        *(u32 *)(flags_page + 0x14A0) |= 0x8000;
        return;
    }

    body->counter++;
    if (body->mode == 2) {
        render->angle_z += 0x40;
    } else {
        trig_value = rsin((s16)body->counter << 7);
        body->vertical_offset += trig_value << 5;
    }
    if (body->mode == 0) {
        body->spin_phase &= 0x1F;
        if ((s16)body->spin_phase < 0x10) {
            render->angle_y += 0x80;
        }
        render->angle_y = ((render->angle_y + 0x400) & 0x7FF) - 0x400;
        body->spin_phase++;
    }
    if (render->frame_entry != 0) {
        advance_sprite_animation_and_textures(render);
    }
    trig_value = rcos(controls->view.camera_rotation.parts.viewAngle);
    position->x.w.i = (trig_value * body->radius >> 11) + body->target_x.w.i;
    trig_value = rsin(controls->view.camera_rotation.parts.viewAngle);
    position->y.w.i = (trig_value * body->radius >> 11) + body->target_y.w.i;
    position->z.v = body->vertical_offset + body->height.v + (body->height_bias << 15);
}



typedef struct S_800BA074_1 {
    u8 pad_00[0x3D7C];
    ActorRecord *ring_anchor;
} S_800BA074_1;


/* Creates three linked display objects for the selection and initializes their appearance. */
void *create_item_target_selector(DungeonItemEntry *selection_data) {
    ObjectNodeHeader *objects[3];
    ObjectPosition *layout;
    ObjectNodeHeader **object_slot;
    s32 part_index;
    S_800BA074_1 *global_page;
    s32 last_part;

    if (has_enough_available_nodes(3) == 0) {
        return 0;
    }

    part_index = 0;
    last_part = 2;
    layout = &view_reference_entity;
    global_page = (S_800BA074_1 *)0x800E0000;
    object_slot = objects;
    do {
        *object_slot = allocate_flagged_object_node(0x12);
        if (*object_slot != 0) {
            ItemTargetMarkerBody *part_state;
            ObjectPosition *transform;
            SpriteFrameState *sprite;

            (*object_slot)->update_callback = update_item_target_marker;
            if (part_index == last_part) {
                register_node(objects[2], draw_linked_sprites_clipped);
            } else {
                ObjectNodeHeader *object;
                void *state_def;
                object = *object_slot;
                state_def = project_sprite_chain;
                register_node(object, state_def);
            }
            transform = (*object_slot)->position;
            transform->x.w.i = ((u16)layout->x.w.i);
            transform->y.w.i = ((u16)layout->y.w.i);
            sprite = (*object_slot)->sprite;
            sprite->scale_x = sprite->scale_y = 0x1000;
            sprite->color.word = 0x2C808080;
            sprite->depth_bias = 4;

            if (part_index == 0) {
                select_nearby_target_and_initialize_slot(objects[0], transform, 8, camera_depth_target[0]);
                sprite->source = lookup_item_category_mapped_value(selection_data->kind, selection_data->subtype);
            } else if (part_index == 1) {
                sprite->source = item_target_selector_sprite_commands;
            } else {
                select_record_entry_and_value(sprite, menu_effect_sprite_entries, 0);
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            }

            part_state = NODE_BODY(*object_slot);
            part_state->height.w.i = ((u16)layout->z.w.i) - entity_height_offsets[0];
            part_state->target = &primary_actor_record;
            part_state->mode = part_index;
            part_state->target_x.w.i = transform->x.w.i;
            part_state->target_y.w.i = transform->y.w.i;
            if (part_index != 0) {
                part_state->leader = objects[0];
            } else {
                part_state->selection_data = selection_data;
            }
            if (is_selectable_menu_target(global_page->ring_anchor->tail.player.familiars[0]) != 0) {
                part_state->timer = 8;
                part_state->target = &global_page->ring_anchor->tail.player.familiars[0];
                if (part_state->mode == last_part) {
                    sprite->color.word = 0x101080;
                }
            } else if (is_selectable_menu_target(global_page->ring_anchor->tail.player.familiars[1]) != 0) {
                part_state->timer = 8;
                part_state->target = &global_page->ring_anchor->tail.player.familiars[1];
                if (part_state->mode == last_part) {
                    sprite->color.word = 0x801010;
                }
            }
        }

        part_index++;
        object_slot++;
    } while (part_index < 3);

    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
    build_floating_number_widget(0, 0x27, 0x40, 0x209, 0, 0);
    build_owned_floating_number_widget(selection_data, 0x4C, 0x50, 0x200, 0, 2);
    return objects[0];
}



/* Test flag 0x20000 for a valid object outside the excluded state. */
s32 is_selectable_menu_target(ActorRecord *actor) {
    if ((actor == NULL) || ((actor->species == MONSTER_U_BOAT) && (actor->tail.scratch.u_boat.aura_active == 1))) {
        return 0;
    }
    if ((actor->flags1C & ACTOR_PLAYER_AWARE)) {
        return 1;
    }
    return 0;
}


/* Initialize scratchpad quad coordinates and process each linked node. */
s32 draw_linked_quad_chain(PulsingTileSpriteBody *node_payload, ObjectPosition *position, SpriteFrameState *sprite) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next;

    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz =
        scratch->vertices[3].vz = 0;
    scratch->vertices[0].vx = scratch->vertices[2].vx = -31;
    scratch->vertices[1].vx = scratch->vertices[3].vx = 31;
    scratch->vertices[0].vy = scratch->vertices[1].vy = -31;
    scratch->vertices[2].vy = scratch->vertices[3].vy = 31;

    for (;;) {
        draw_projected_quad_with_depth_bias(node_payload, position, sprite, sprite->depth_bias);
        next = NODE_HEADER(node_payload)->chain_next;
        if (next == 0) {
            break;
        }
        node_payload = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
    return 0;
}

extern struct MATRIX *CompMatrix(void *, void *, void *);
void PushMatrix(void);
extern struct MATRIX *ReadRotMatrix(void *);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern u32 RotAverage4(void *, void *, void *, void *, void *, void *,
                         void *, void *, void *, void *);
extern struct MATRIX *RotMatrix(void *, void *);
extern void AddPrim(void *, void *, ...);
struct POLY_F4;
extern void SetPolyF4(struct POLY_F4 *);
struct DR_MODE;
extern void SetDrawMode(struct DR_MODE *, s32, s32, s32, RECT *);

/* Project a quad and enqueue it with its draw mode when depth and screen bounds allow. */
void draw_projected_quad_with_depth_bias(PulsingTileSpriteBody *unused, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    SpriteQuadScratch *scratch;
    POLY_F4 *prim;
    GpuContext **state_slot;
    SVECTOR *rotation;
    MATRIX *local_matrix;
    MATRIX *view_matrix;
    MATRIX *combined_matrix;
    SVECTOR *vertex_0;
    SVECTOR *vertex_1;
    SVECTOR *vertex_2;
    SVECTOR *vertex_3;
    s32 *transform_flags;
    s32 *depth_cue;
    GpuContext *state;
    POLY_F4 *quad;
    DR_MODE *draw_mode;
    u32 ot_index;
    u32 clip_test;
    s32 first_pair_visible;
    s32 first_three_visible;
    s32 third_visible;
    s32 corner_visible;

    (void)unused;
    state = g_game_work.draw_buffer;
    scratch = SPRITE_SCRATCH;
    scratch->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->matrix_D0.t[0] = position->x.w.i;
    scratch->matrix_D0.t[1] = position->y.w.i;
    scratch->matrix_D0.t[2] = position->z.w.i;
    prim = state->packetCursor;
    state_slot = &g_game_work.draw_buffer;

    PushMatrix();
    rotation = &scratch->angles;
    local_matrix = &scratch->matrix_D0;
    /* BYTES: Clear the first two angle halves with one word store. */
    *(u32 *)&scratch->angles.vx = 0;
    scratch->angles.vz = 0;
    RotMatrix(rotation, local_matrix);
    view_matrix = &scratch->view_matrix;
    ReadRotMatrix(view_matrix);
    view_matrix = &scratch->view_matrix;
    local_matrix = &scratch->matrix_D0;
    combined_matrix = &scratch->matrix_50;
    CompMatrix(view_matrix, local_matrix, combined_matrix);
    combined_matrix = &scratch->matrix_50;
    SetTransMatrix(combined_matrix);
    combined_matrix = &scratch->matrix_50;
    SetRotMatrix(combined_matrix);

    depth_cue = &scratch->depth_cue;
    transform_flags = &scratch->gte_flag;
    vertex_0 = &scratch->vertices[0];
    vertex_1 = &scratch->vertices[1];
    vertex_2 = &scratch->vertices[2];
    vertex_3 = &scratch->vertices[3];
    ot_index = (RotAverage4(vertex_0, vertex_1, vertex_2, vertex_3,
                              &prim->x0, &prim->x1, &prim->x2, &prim->x3,
                              depth_cue, transform_flags) -
                depth_bias) - 8;
    scratch->sort_depth = ot_index;

    if (ot_index < 0x1E0U) {
        first_pair_visible = 0;
        clip_test = prim->x0;
        clip_test = (u16)(clip_test + 0x20);
        if (clip_test < 0x181U) {
            clip_test = prim->y0;
            clip_test = (u16)(clip_test + 0x20);
            first_pair_visible = clip_test < 0x121U;
        }
        corner_visible = 0;
        clip_test = prim->x1;
        clip_test = (u16)(clip_test + 0x20);
        if (clip_test < 0x181U) {
            clip_test = prim->y1;
            clip_test = (u16)(clip_test + 0x20);
            corner_visible = clip_test < 0x121U;
        }
        first_three_visible = 0;
        first_pair_visible |= corner_visible;
        clip_test = prim->x2;
        clip_test = (u16)(clip_test + 0x20);
        if (clip_test < 0x181U) {
            clip_test = prim->y2;
            clip_test = (u16)(clip_test + 0x20);
            first_three_visible = clip_test < 0x121U;
        }
        corner_visible = 0;
        third_visible = first_three_visible;
        first_three_visible = first_pair_visible | third_visible;
        clip_test = prim->x3;
        clip_test = (u16)(clip_test + 0x20);
        if (clip_test < 0x181U) {
            clip_test = prim->y3;
            clip_test = (u16)(clip_test + 0x20);
            corner_visible = clip_test < 0x121U;
        }
        clip_test = first_three_visible | corner_visible;

        if (clip_test != 0) {
            /* The command and colors share one GPU word. */
            *(s32 *)&prim->red = sprite->color.word;
            SetPolyF4(prim);
            quad = prim;
            draw_mode = (DR_MODE *)(prim + 1);
            prim->code |= 2;
            prim = (POLY_F4 *)(draw_mode + 1);
            AddPrim(scratch->ordering_table + scratch->sort_depth, quad);
            SetDrawMode(draw_mode, (s32)0, (s32)0, 0x20, 0);
            AddPrim(scratch->ordering_table + scratch->sort_depth, draw_mode);
        }
    }

    (*state_slot)->packetCursor = prim;
    PopMatrix();
}

extern s32 rsin(s32, ...);

/* Updates enabled output channels with a shared value and sets flags when active. */
void update_pulsing_sprite_color(PulsingTileSpriteBody *channel_config, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s8 channel_value;

    if (pulsing_tile_sprite_remove_flag != 0) {
        NODE_MARK_REMOVE(channel_config);
    }
    channel_value = (rsin(g_game_work.frame_counter << 8) >> 7) - 0x80;
    if (channel_config->channels.c.r != 0) {
        sprite->color.c.r = channel_value;
    }
    if (channel_config->channels.c.g != 0) {
        sprite->color.c.g = channel_value;
    }
    if (channel_config->channels.c.b != 0) {
        sprite->color.c.b = channel_value;
    }
}

/* Externals (never defined here -- the overlay gate's linker resolves them). */

/* Creates an object at the tile center with the supplied Z coordinate and user data. */
void *create_pulsing_tile_sprite(u16 tile_x, u16 tile_y, s16 coord_z, s32 user_data) {
    ObjectNodeHeader *object;
    ObjectPosition *position;

    object = allocate_flagged_object_node(0x202);
    if (object != 0) {
        PulsingTileSpriteBody *body;

        object->update_callback = update_pulsing_sprite_color;
        register_node(object, draw_linked_quad_chain);
        position = object->position;
        position->x.w.i = (((u32)tile_x & 0xFFFFU) * 64) + 0x20;
        position->y.w.i = (((u32)tile_y & 0xFFFFU) * 64) + 0x20;
        position->z.w.i = coord_z;
        body = NODE_BODY(object);
        body->channels.word = user_data;
    }
    return object;
}

/* Updates marked dungeon tiles for the selected entity, mode, and facing. */
void update_selection_tile_markers(ActorRecord *entity, s32 selection) {
    s16 surface_height;
    s32 height;
    s16 forward_height;
    s16 adjacent_height;
    s16 range_height;
    s32 *tile_list;
    s32 direction;
    s32 mode;
    s16 mode_index;
    s32 forward_steps;
    s32 adjacent_steps;
    u32 tile_z;
    u32 tile_x;
    u8 entry_id;
    u8 entry_type;
    u16 angle;
    ActorRecord *child;
    ObjectPosition *child_position;
    ObjectPosition *position;

    if (entity == NULL) {
        menu_effect_cached_actor = NULL;
        flag_nodes_with_callback_for_removal(update_pulsing_sprite_color);
        return;
    }
    tile_list = update_pulsing_sprite_color;
    if (menu_effect_cached_actor != entity || menu_effect_cached_facing != entity->facing || menu_effect_cached_selection != (selection & 0xFFFF)) {
        angle = entity->facing;
        menu_effect_cached_actor = entity;
        menu_effect_cached_selection = selection;
        menu_effect_cached_facing = angle;
        flag_nodes_with_callback_for_removal(update_pulsing_sprite_color);
        direction = (entity->facing >> 9) & 7;
        mode = selection & 0x3FFF;
        position = NODE_HEADER(entity)->position;
        height = entity->ground_height;
        tile_x = (u16)position->x.w.i >> 6;
        tile_z = (u16)position->y.w.i >> 6;
        mode_index = mode;
        if (mode_index == 8) {
            forward_steps = 1;
            if ((entity->species == MONSTER_TROLL) && (entity->carried_item.subtype == 0xF)) {
                forward_steps = 0xA;
            }
            if (forward_steps > 0) {
                do {
                    forward_height = height - 0x20;
                    tile_x += dir_step_x[direction];
                    tile_z += dir_step_y[direction];
                    surface_height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_z),
                        forward_height);
                    height = surface_height;
                    if (height >= 0x201) {
                        break;
                    }
                    create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_z & 0xFFFF, height, 0xFF);
                    forward_steps -= 1;
                } while (forward_steps > 0);
            } else {
                return;
            }
            return;
        }
        if (mode_index == 11) {
            for (adjacent_steps = 1; adjacent_steps > 0; adjacent_steps--) {
                adjacent_height = height - 0x20;
                tile_x += dir_step_x[direction];
                tile_z += dir_step_y[direction];
                surface_height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_z),
                    adjacent_height);
                height = surface_height;
                if (height >= 0x201) {
                    break;
                }
                create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_z & 0xFFFF, height, 0xFF00);
            }
            return;
        }
        if (mode_index == 12) {
            create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_z & 0xFFFF, height, 0xFFFF);
            return;
        }
        if ((u32) (mode - 1) >= 3U) {
            return;
        }
        entry_id = entity->abilities[mode_index - 1].id;
        entry_type = item_action_definitions[entry_id].kind;
        if (entry_type == 1) {
            forward_steps = action_forward_tile_ranges[entry_id] & 0x1F;
            if (forward_steps > 0) {
                do {
                    range_height = height - 0x20;
                    tile_x += dir_step_x[direction];
                    tile_z += dir_step_y[direction];
                    surface_height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_z),
                        range_height);
                    height = surface_height;
                    if (height >= 0x201) {
                        break;
                    }
                    create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_z & 0xFFFF, height, 0xFF);
                    forward_steps -= 1;
                } while (forward_steps > 0);
            }
        } else if (entry_type == 2) {
            child = entity->target;
            if (child != NULL) {
                child_position = NODE_HEADER(child)->position;
                create_pulsing_tile_sprite((u16)child_position->x.w.i >> 6, (u16)child_position->y.w.i >> 6,
                    child->ground_height, 0xFF);
            }
        }
    }
}

typedef struct Scratch_800B5448 Scratch_800B5448;

struct Scratch_800B5448 {
    u16 values[3];
    u8 pad06[0x1A];
    u32 *ordering_table;
    u8 pad24[0x4C];
    u16 x70;
    u16 y72;
    u16 z74;
    u8 pad76[2];
    u16 x78;
    u16 y7A;
    u16 z7C;
    u8 pad7E[0x42];
    s32 length;
};

extern s32 rsin(s32, ...);
extern s32 rcos(s32, ...);
extern s32 RotTransPers(void *, void *, void *, void *);
extern void AddPrim(void *, void *, ...);
extern void SetDrawMode(struct DR_MODE *, s32, s32, s32, RECT *);
extern s16 func_80069EF8(void);

/* Advances particle levels and emits colored effect primitives into the dungeon display list. */
s32 draw_particle_effect_primitives(ActorLinkedParticleEffectBody *body, ObjectPosition *position) {
    GpuContext *root = g_game_work.draw_buffer;
    GameWork *root_slot = &g_game_work;
    void *packet_cursor = root->packetCursor;
    Scratch_800B5448 *scratch;
    s16 particle = 0;
    s32 *scratch_90 = &PACKED_SHADED_QUAD_SCRATCH->depth_cue;
    s32 *scratch_94;

    body->drawn_count = 0;
    scratch = (Scratch_800B5448 *)0x1F800000;
    scratch->ordering_table = &root_slot->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->values[0] = position->x.w.i;
    scratch->values[1] = position->y.w.i;
    scratch_94 = &PACKED_SHADED_QUAD_SCRATCH->gte_flag;
    scratch->values[2] = position->z.w.i;
    do {
        POLY_G4 *quad;
        POLY_G4 *quad_3;
        s16 intensity;
        s8 particle_level;
        POLY_G4 *quad_2;
        DR_MODE *mode;
        u8 drawn_count;
        s32 particle_index;

        body->particle_values[particle] += 4;
        if ((s8)body->particle_values[particle] >= 48) {
            if (body->stop_recycling != 0) {
                body->particle_values[particle] = 48;
                continue;
            }
            body->particle_values[particle] = 0;
        }
        particle_index = particle;
        quad = packet_cursor;
        *(s32 *)&quad->red0 = 0;
        *(s32 *)&quad->red1 = 0;
        scratch->x70 = scratch->values[0] +
            ((rcos((particle_index + ((s16)body->rotation_tick << 6)) << 7) << 4) >> 11);
        scratch->x78 = scratch->x70;
        scratch->y72 = scratch->values[1] +
            ((rsin((particle_index + ((s16)body->rotation_tick << 6)) << 7) << 4) >> 11);
        scratch->y7A = scratch->y72;
        scratch->z74 = scratch->values[2] -
            (s8)body->particle_values[particle_index] * 2;
        scratch->z7C = scratch->z74 + 64;

        intensity = func_80069EF8();
        particle_level = (s8)body->particle_values[particle_index];
        if (particle_level >= 33) {
            intensity = intensity / (particle_level - 32);
        } else if (particle_level < 16) {
            intensity = intensity / (16 - particle_level);
        }
        quad_3 = packet_cursor;
        quad_3->red2 = (body->owner->flags14 & 1)
            ? intensity : 0;
        quad_3->red3 =
            quad_3->red2;
        quad_3->green2 = (body->owner->flags14 & 4)
            ? intensity : 0;
        quad_3->green3 =
            quad_3->green2;
        quad_3->blue2 = (body->owner->flags14 & 2)
            ? intensity : 0;
        quad_3->blue3 =
            quad_3->blue2;

        quad_2 = packet_cursor;
        scratch->length = RotTransPers(&scratch->x70, &quad_2->x0, scratch_90, scratch_94);
        *(s32 *)&quad_2->x1 = *(s32 *)&quad_2->x0;
        quad_2->x1 += 4;
        scratch->length += RotTransPers(&scratch->x78, &quad_2->x2, scratch_90, scratch_94);
        *(s32 *)&quad_2->x3 = *(s32 *)&quad_2->x2;
        quad_2->x3 += 2;
        scratch->length >>= 1;
        ((GpuLinkTag *)&quad_2->tag)->len = 8;
        quad_2->code = 58;
        AddPrim(&scratch->ordering_table[scratch->length], quad_2);
        packet_cursor = quad_2 + 1;
        mode = packet_cursor;

        SetDrawMode(mode, 0, 0, 96, 0);
        AddPrim(&scratch->ordering_table[scratch->length], mode);
        packet_cursor = mode + 1; body->drawn_count++;
    } while ((particle = particle + 1) < 32);
    root_slot->draw_buffer->packetCursor = packet_cursor;
    return 0;
}



/* Initializes random values, advances counters, and flags the object when inactive. */
void update_actor_linked_particle_effect(ActorLinkedParticleEffectBody *body) {
    s16 next_index;
    s16 state;
    s16 sample_index;

    state = body->phase;
    if (state != 0) {
        if (state != 1) {
            return;
        }
    } else {
        sample_index = 0;
        do {
            body->particle_values[sample_index] = rand() & 0x1F;
            next_index = sample_index + 1;
            sample_index = next_index;
        } while (next_index < 0x40);
        body->rotation_tick = 0;
        body->stop_recycling = 0;
        body->particle_values[0x20] = 0;
        body->drawn_count = 1;
        register_node(NODE_HEADER(body), draw_particle_effect_primitives);
        body->phase++;
    }
    body->rotation_tick++;
    if ((s16) body->rotation_tick >= 0x11) {
        body->rotation_tick = 0;
    }
    body->particle_values[0x20]++;
    if ((s8) body->particle_values[0x20] >= 0x21) {
        body->particle_values[0x20] = 0x20;
        body->stop_recycling = 1;
    }
    if (body->drawn_count == 0) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates an object linked to the source data and copies its record fields. */
void create_actor_linked_effect(ActorRecord *actor) {
    ObjectNodeHeader *created_object;
    ActorLinkedParticleEffectBody *body;

    created_object = allocate_list_node(0x202, &NODE_HEADER(actor)->next);
    if (created_object != 0) {
        body = NODE_BODY(created_object);
        created_object->update_callback = update_actor_linked_particle_effect;
        body->owner = actor;
        created_object->position = NODE_HEADER(actor)->position;
        body->facing = actor->facing;
        play_sound_if_enabled(0x703);
    }
}

/* Updates the object's countdown and triggers an effect when it expires. */
void update_timed_tile_effect(TimedTileEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 ticks_left;

    if (g_dungeon_status.flags & 0x10) {
        body->ticks_left--;
        if ((s16)body->ticks_left <= 0) {
            if (body->tile_flag_mode == 1) {
                update_map_cell_flags_with_item_limit(body->tile_x, body->tile_y, 2);
            } else {
                update_map_cell_flags_with_item_limit(body->tile_x, body->tile_y, 0x10);
            }
            clear_slot_and_detach_entity(body->slot_index);
            return;
        }
    }
    sprite->angle_z += 0x40;
}
/* Work of the pulsing colour fade: the sprite it waits on, the pulse counters and which channels pulse. */
typedef struct PulsingColorFade {
    SpriteFrameState *watched_sprite;
    u8 pad04[0x0D - 4];
    u8 field0D;
    u8 pad0E[0x14 - 0x0E];
    s16 state;
    s16 fade_ticks;
    u16 channels; /* 1 red, 2 green, 4 blue */
    s16 phase;
} PulsingColorFade;
/* Animates the target amount and selected channels, then marks the effect finished after fading. */
void update_pulsing_color_fade(PulsingColorFade *effect, void *unused_position, SpriteFrameState *sprite)
{
    u16 next_phase;
    s8 pulse_value;
    u8 pulse_step;
    s16 fade_ticks;
    s16 next_fade_ticks;
    switch (effect->state) {
    case 0:
    {
        s16 phase = effect->phase;
        u16 amount = sprite->scale_y + (phase * 0x10);
        sprite->scale_y = amount;
        if (amount < 0x4001U) {
            sprite->scale_y = 0x4000;
            effect->state = ((s16) effect->state) + 1;
        }
    }
    /* fallthrough */
    case 1:
        if ((effect->watched_sprite->scale_y & 0x8000) != 0) {
            effect->fade_ticks = 4;
            effect->state = 2;
        }
        break;
    case 2:
        fade_ticks = effect->fade_ticks;
        if (fade_ticks != 0) {
            u16 amount = sprite->scale_y;
            sprite->scale_y = amount - (((s32) amount) / fade_ticks);
        }
        next_fade_ticks = ((u16) effect->fade_ticks) - 1;
        effect->fade_ticks = next_fade_ticks;
        if (next_fade_ticks < 0) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        break;
    }
    next_phase = effect->phase;
    next_phase += 1;
    pulse_value = (effect->field0D - 4) & 0xBF;
    /* BYTES: the loop that runs once is needed to match the original; the plain statement does not. */
    do {
        effect->phase = next_phase;
    }
    while (0);
    effect->field0D = pulse_value;
    pulse_step = effect->phase;
    pulse_step &= 0x1F;
    if ((next_phase & 0x20) != 0) {
        pulse_value = 0x30 - pulse_step;
    }
    else {
        pulse_value = pulse_step + 0x10;
    }
    if (effect->channels & 1) {
        sprite->color.c.r = pulse_value;
    }
    if (effect->channels & 2) {
        sprite->color.c.g = pulse_value;
    }
    if (effect->channels & 4) {
        sprite->color.c.b = pulse_value;
    }

}

extern void AddPrim(void *, void *, ...);
extern void SetDrawArea(void *, void *);
extern void SetPriority(void *, s32, s32);

/* Queues a line or filled rectangle with optional content and drawing state commands. */
void draw_sprite_or_fill_rect(s32 *line_start, s32 *line_end, GpuRect *rect, s16 fill, void *content_id)
{
    Position bottom_center;
    GpuContext **state_addr;
    GpuContext *state;
    GpuContext *buf;
    u32 *ordering_table;
    ScreenLinePacket *packet;
    TILE *tile;
    u8 *primitive;
    s32 y;
    s16 odd;

    state_addr = &g_game_work.draw_buffer;
    state = g_game_work.draw_buffer;
    ordering_table = &state->orderTag[528];
    odd = state != upper_draw_context;

    if (content_id != 0) {
        primitive = state->packetCursor; state->packetCursor += 0xC;
        SetPriority(primitive, 0, 0);
        AddPrim(ordering_table, primitive);

        bottom_center.x = rect->x + (s16)rect->data.half.z / 2;
        bottom_center.y = rect->y + rect->data.half.w;
        draw_transformed_sprite_with_clip_rect(content_id, rect, &bottom_center, 0, 0);
        buf = g_game_work.draw_buffer;
        primitive = buf->packetCursor; buf->packetCursor += 0xC;
        SetPriority(primitive, 1, 0);
        AddPrim(ordering_table, primitive);
    } else if (fill == 0) {
        packet = state->packetCursor;
        state->packetCursor = packet + 1;
        packet->endpoints.words[0] = *line_start;
        packet->endpoints.words[1] = *line_end;
        if (odd) {
            /* In line mode the high half of each word holds an endpoint Y. */
            packet->endpoints.rect.y -= 0xE0;
            packet->endpoints.rect.data.half.w -= 0xE0;
        }
        packet->tag.len = 3;
        packet->color.word = 0;
        packet->color.c.code = 0x40;
        AddPrim(ordering_table, packet);

        buf = g_game_work.draw_buffer;
        primitive = buf->packetCursor; buf->packetCursor += 0xC;
        SetPriority(primitive, 0, 0);
        AddPrim(ordering_table, primitive);
    }

    if (fill != 0) {
        buf = *state_addr;
        tile = buf->packetCursor;
        buf->packetCursor = tile + 1;
        *(u32 *)&tile->r0 = 0x60000000;
        ((GpuLinkTag *)&tile->tag)->len = 3;
        tile->x0 = rect->x;
        y = rect->y;
        if (odd) {
            y -= 0xE0;
        }
        tile->y0 = y;
        tile->w = rect->data.half.z;
        tile->h = rect->data.half.w;
        AddPrim(ordering_table, tile);

        buf = *state_addr;
        primitive = buf->packetCursor; buf->packetCursor += 0xC;
        SetPriority(primitive, 0, 1);
        AddPrim(ordering_table, primitive);

        buf = *state_addr;
        primitive = buf->packetCursor; buf->packetCursor += 0xC;
        SetDrawArea(primitive, rect);
        AddPrim(ordering_table, primitive);
    }
}

extern s32 rsin(s32, ...);
extern s32 rcos(s32, ...);



/* Draws a growing five-point pattern and updates its rotating fade-out effect. */
void update_five_point_effect(FivePointEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    GpuRectBuffer draw_params;
    s16 start_xy[2];
    s16 end_xy[2];
    s16 end_y;
    s16 line_angle;
    s16 arc_length;
    s32 arc_angle;
    s32 base_angle;
    s32 start_angle = -0x400;
    s32 radius_decay;
    s32 packet_or_angle;
    SpriteFrameState *animated_sprite;
    SpriteFrameState *saved_sprite;
    s32 segment_index;
    s32 point_index;
    u16 rotation;
    u8 red;
    u8 green;
    u8 blue;
    SpriteColor *color;

    draw_params.words[0] = 0x01000340;
    draw_params.words[1] = 0x460044;
    animated_sprite = (SpriteFrameState *)effect->animation_header;
    advance_sprite_animation_and_textures(animated_sprite);
    saved_sprite = sprite;
    NODE_HEADER(effect)->sprite = animated_sprite;
    draw_sprite_or_fill_rect(NULL, NULL, &draw_params.rect, 0, effect);
    base_angle = start_angle;
    for (point_index = 0; point_index < 5; point_index++) {
        packet_or_angle = base_angle << 0x10;
        packet_or_angle >>= 0x10;
        start_xy[0] = (rcos(packet_or_angle) >> 7) + 0x362;
        start_xy[1] = (rsin(packet_or_angle) >> 7) + 0x122;
        packet_or_angle += 0x999;
        end_xy[0] = (rcos(packet_or_angle) >> 7) + 0x362;
        end_y = (rsin(packet_or_angle) >> 7) + 0x122;
        end_xy[1] = end_y;
        arc_angle = calculate_planar_heading(start_xy[0], start_xy[1], end_xy[0], end_y);
        line_angle = arc_angle;
        end_xy[0] = (u16) start_xy[0] + ((s32) (rcos(line_angle) * effect->point_radii[point_index])
            >> 0xB);
        end_xy[1] = (u16) start_xy[1] + ((s32) (rsin(line_angle) * effect->point_radii[point_index])
            >> 0xB);
        effect->point_angles[point_index] = base_angle;
        base_angle += 0x999;
        draw_sprite_or_fill_rect(start_xy, end_xy, &draw_params.rect, 0, NULL);
    }
    base_angle = start_angle;
    for (point_index = 0; point_index < 5; point_index++) {
        packet_or_angle = base_angle << 0x10;
        packet_or_angle >>= 0x10;
        start_xy[0] = (rcos((s16) packet_or_angle) >> 7) + 0x362;
        start_xy[1] = (rsin((s16) packet_or_angle) >> 7) + 0x122;
        arc_angle = base_angle;
        for (segment_index = 0; segment_index < effect->point_radii[point_index]; segment_index++) {
            packet_or_angle = arc_angle + 0x19;
            arc_angle = packet_or_angle;
            packet_or_angle <<= 16;
            packet_or_angle >>= 16;
            end_xy[0] = (rcos(packet_or_angle) >> 7) + 0x362;
            end_xy[1] = (rsin((s16)packet_or_angle) >> 7) + 0x122;
            draw_sprite_or_fill_rect(start_xy, end_xy, &draw_params.rect, 0, NULL);
            start_xy[0] = (u16) end_xy[0];
            start_xy[1] = (u16) end_xy[1];
        }
        arc_length = ++effect->point_radii[point_index];
        base_angle += 0x333;
        if (arc_length >= 0x1F) {
            effect->point_radii[point_index] = 0x1F;
            if (effect->phase == 0) {
                if (effect->completion_routine() != 0) {
                    effect->particle_height = 0x120;
                    effect->phase++;
                    play_sound_if_enabled(0x603);
                }
            }
            effect->unk_4C = 0x20;
        }
    }
    draw_sprite_or_fill_rect(NULL, NULL, &draw_params.rect, 1, NULL);
    NODE_HEADER(effect)->sprite = saved_sprite;
    if (effect->phase != 0) {
        effect->orbit_angle += 0x100;
        for (point_index = 0; point_index < 4; point_index++) {
            rotation = effect->orbit_angle + 0x400;
            effect->orbit_angle = rotation;
            create_orbiting_color_particle(position->x.w.i, position->y.w.i, position->z.w.i, (s16) rotation,
                (s32) effect->particle_height, (s32) effect->orbit_speed,
                effect->particle_color.word, 6);
        }
        if (effect->orbit_speed < 0x20) {
            effect->orbit_speed++;
        }
        if (effect->phase == 1) {
            effect->phase_timer++;
            if ((s16) effect->phase_timer >= 0x21) {
                effect->phase_timer = 0x10; effect->phase++;
                return;
            }
        } else {
            red = effect->particle_color.c.r;
            color = &effect->particle_color;
            color->c.r = red - ((s32) red / (s16) effect->phase_timer);
            green = color->c.g;
            color->c.g = green - ((s32) green / (s16) effect->phase_timer);
            blue = color->c.b;
            color->c.b = blue - ((s32) blue / (s16) effect->phase_timer);
            radius_decay = effect->particle_height / (s16) effect->phase_timer;
            effect->particle_height -= radius_decay;
            effect->phase_timer--;
            if ((s16)effect->phase_timer <= 0) {
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                NODE_HEADER(effect)->flags |= OBJECT_REMOVE_PENDING;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        }
    }
}



/* Render the linked menu nodes starting at this body, position and sprite. */
s32 draw_linked_menu_sprites(u8 *buffer, ObjectPosition *position, SpriteFrameState *sprite) {
    draw_linked_sprites_clipped(buffer, position, sprite);
    return 0;
}


/* Creates an effect at the tile center and initializes its rendering and five angles. */
void *create_five_point_effect(s16 tile_x, s16 tile_y, s16 pos_z, void *transform_data, s16 scale, s32 setup_word_5c,
    s32 (*completion_routine)(void)) {
    GpuRectBuffer call_data;
    s16 angle;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteFrameState *render_data;
    FivePointEffectBody *setup_base;

    call_data.words[0] = 0x01000340;
    call_data.words[1] = 0x01000080;
    draw_sprite_or_fill_rect(0, 0, &call_data.rect, 1, 0);
    effect = allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (effect != NULL) {
        s32 angle_index;

        play_sound_if_enabled(0x704);
        effect->update_callback = update_five_point_effect;
        register_node(effect, draw_linked_menu_sprites);
        position = effect->position;
        position->x.w.i = ((s32) (tile_x << 0x10) >> 0xA) + 0x20;
        position->y.w.i = ((s32) (tile_y << 0x10) >> 0xA) + 0x20;
        position->z.w.i = pos_z;
        render_data = effect->sprite;
        render_data->source = &familiar_restore_sprite_data;
        render_data->scale_x = render_data->scale_y = 0x1000;
        render_data->color.word = 0x808080;
        render_data->depth_bias = 8;
        setup_base = NODE_BODY(effect);
        select_record_entry_and_value(setup_base->animation_header, transform_data, 0);
        setup_base->scale_x = setup_base->scale_y = scale;
        setup_base->initial_color.word = 0x808080;
        angle = -0x400;
        setup_base->particle_color.word = setup_word_5c;
        angle_index = 0;
        setup_base->completion_routine = completion_routine;
        do {
            setup_base->point_angles[angle_index] = angle;
            angle += 0x999;
            angle_index += 1;
        } while (angle_index < 5);
        select_nearby_target_and_initialize_slot(&scene_object_list_anchor.next, &view_reference_entity.x.v, 8, 0x300);
    }
    return effect;
}




extern s32 rsin(s32, ...);
extern s32 rcos(s32, ...);

/* Updates angular motion and fades three channels in, holds them, then fades them out. */
void update_orbiting_color_particle(OrbitingColorParticleBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.w.i = body->center_x + (rcos(body->angle) >> body->shift);
    position->y.w.i = body->center_y + (rsin(body->angle) >> body->shift);
    body->angle = body->angle + body->angle_step;
    sprite->angle_z = body->angle + 0x400;

    if (body->mode == 0) {
        sprite->color.c.r = sprite->color.c.r + (body->target_color.c.r - sprite->color.c.r) / body->count;
        sprite->color.c.g = sprite->color.c.g + (body->target_color.c.g - sprite->color.c.g) / body->count;
        sprite->color.c.b = sprite->color.c.b + (body->target_color.c.b - sprite->color.c.b) / body->count;
        body->count--;
        if (body->count <= 0) {
            body->count = 8;
            body->mode++;
        }
    } else if (body->mode == 1) {
        body->count--;
        if (body->count <= 0) {
            body->count = 4;
            body->mode++;
        }
    } else {
        sprite->color.c.r = sprite->color.c.r - sprite->color.c.r / body->count;
        sprite->color.c.g = sprite->color.c.g - sprite->color.c.g / body->count;
        sprite->color.c.b = sprite->color.c.b - sprite->color.c.b / body->count;
        body->count--;
        if (body->count <= 0) {
            NODE_MARK_REMOVE(body);
        }
    }
}




extern struct MATRIX *CompMatrix(void *, void *, void *);
void PushMatrix(void);
extern struct MATRIX *ReadRotMatrix(void *);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern u32 RotAverage4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *);
extern struct MATRIX *RotMatrix(void *, void *);
extern void AddPrim(void *, void *, ...);
extern void SetPolyG4(struct POLY_G4 *);
extern void SetDrawMode(struct DR_MODE *, s32, s32, s32, RECT *);

/* Projects and queues a shaded quad with optional semitransparency. */
void draw_shaded_vertical_quad(OrbitingColorParticleBody *body, ObjectPosition *position, SpriteFrameState *sprite, s32 unused_draw_value)
{
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GpuContext **render_ctx = &g_game_work.draw_buffer;
    POLY_G4 *prim;
    u32 depth_index;
    s32 color_word;
    s16 end_z;

    scratch->ordering_table = &(*render_ctx)->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->matrix_D0.t[0] = position->x.w.i;
    scratch->matrix_D0.t[1] = position->y.w.i;
    scratch->matrix_D0.t[2] = position->z.w.i;
    prim = (*render_ctx)->packetCursor;

    PushMatrix();

    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    ReadRotMatrix(&scratch->view_matrix);
    CompMatrix(&scratch->view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);

    scratch->vertices[0].vz = scratch->vertices[1].vz = 0;
    end_z = -body->vertical_extent;
    scratch->vertices[1].vx = scratch->vertices[3].vx = 0x10;
    scratch->vertices[2].vx = 0;
    scratch->vertices[0].vx = 0;
    scratch->vertices[1].vy = 0;
    scratch->vertices[0].vy = 0;
    scratch->vertices[3].vy = 0;
    scratch->vertices[2].vy = 0;
    scratch->vertices[2].vz = scratch->vertices[3].vz = end_z;

    /* The GTE writes each adjacent coordinate pair as a word. */
    depth_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                          &scratch->vertices[2], &scratch->vertices[3],
                          (s32 *)&prim->x0, (s32 *)&prim->x1,
                          (s32 *)&prim->x2, (s32 *)&prim->x3,
                          &scratch->depth_cue, &scratch->gte_flag);
    scratch->sort_depth = depth_index;

    if (depth_index < 0x1E0U) {
        color_word = sprite->color.word;
        /* BYTES: Separate channel stores change the packed color write. */
        *(s32 *)&prim->red2 = 0;
        /* BYTES: Separate channel stores change the packed color write. */
        *(s32 *)&prim->red3 = 0;
        /* BYTES: Separate channel stores change the packed color write. */
        *(s32 *)&prim->red0 = color_word;
        prim->red1 = prim->red0 >> 2;
        prim->green1 = prim->green0 >> 2;
        prim->blue1 = prim->blue0 >> 2;
        SetPolyG4(prim);

        if (sprite->flags & SPRITE_SEMI_TRANS) {
            prim->code |= 2;
        }

        AddPrim(scratch->ordering_table + scratch->sort_depth, prim);
        prim++;

        if (sprite->flags & SPRITE_SEMI_TRANS) {
            DR_MODE *mode = (DR_MODE *)prim;
            SetDrawMode(mode, 0, 0, 0x20, 0);
            AddPrim(scratch->ordering_table + scratch->sort_depth, mode);
            prim = (POLY_G4 *)(mode + 1);
        }
    }

    PopMatrix();
    (*render_ctx)->packetCursor = prim;
}


/* Process each linked state using the signed halfword at data offset 6. */
s32 draw_shaded_quad_chain(OrbitingColorParticleBody *initial_state, ObjectPosition *position, SpriteFrameState *sprite) {
    OrbitingColorParticleBody *state = initial_state;
    ObjectNodeHeader *next_node;

    for (;;) {
        draw_shaded_vertical_quad(state, position, sprite, sprite->depth_bias);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            return 0;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}


/* Creates an object and initializes its position, angle, and state. */
void *create_orbiting_color_particle(s16 x, s16 y, s16 z, s16 angle, s16 vertical_extent, s16 angle_delta, s32 state_word, s16 shift) {
    SpriteFrameState *transform;
    OrbitingColorParticleBody *state;
    ObjectNodeHeader *object;
    ObjectPosition *position;

    object = allocate_list_node(0x202, &scene_object_list_anchor.next);
    if (object != 0) {
        object->update_callback = update_orbiting_color_particle;
        register_node(object, draw_shaded_quad_chain);
        position = object->position;
        state = NODE_BODY(object);
        position->x.w.i = x;
        state->center_x = x;
        position->y.w.i = y;
        state->center_y = y;
        position->z.w.i = z;
        state->origin_z = z;
        transform = object->sprite;
        transform->angle_z = angle + 0x400;
        transform->flags = transform->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        state->angle = angle;
        state->count = 4;
        state->vertical_extent = vertical_extent;
        state->target_color.word = state_word;
        state->angle_step = angle_delta;
        state->shift = shift;
    }
    return object;
}

extern void MoveImage();

// Updates the wrapped scroll offset and copies its source rectangle to two destinations.
void update_wrapped_texture_scroll(WrappedTextureScrollBody *scroll_state) {
    s32 destinationX;
    s32 destinationY;
    s32 offsetOrRectValue;
    s32 scrollStepOrSourceY;
    s16 sourceRect[4];

    destinationX = 0x270;
    offsetOrRectValue = scroll_state->scroll_offset;
    scrollStepOrSourceY = scroll_state->scroll_step;
    destinationY = 0x100;
    offsetOrRectValue = (offsetOrRectValue - scrollStepOrSourceY) & 0x1F;
    scroll_state->scroll_offset = offsetOrRectValue;
    offsetOrRectValue = destinationX;
    sourceRect[0] = offsetOrRectValue;
    scrollStepOrSourceY = scroll_state->scroll_offset;
    offsetOrRectValue = 0x10;
    sourceRect[2] = offsetOrRectValue;
    offsetOrRectValue = 0x20;
    sourceRect[3] = offsetOrRectValue;
    scrollStepOrSourceY += 0x140;
    sourceRect[1] = scrollStepOrSourceY;
    MoveImage(sourceRect, destinationX, destinationY, scroll_state);
    MoveImage(sourceRect, 0x270, 0x120);
}

/* Create an object with update_wrapped_texture_scroll as its update callback and store the supplied scroll step. */
void create_wrapped_texture_scroll(s16 scroll_step) {
    ObjectNodeHeader *object;
    WrappedTextureScrollBody *scroll;

    object = allocate_flagged_object_node(0);
    if (object != 0) {
        object->update_callback = update_wrapped_texture_scroll;
        scroll = NODE_BODY(object);
        scroll->scroll_step = scroll_step;
    }
}


/* Register the draw and update callbacks against the supplied sprite owner. */
ObjectNodeHeader *create_tracked_effect(ObjectNodeHeader *owner, s16 mode, void *frame_table_slot, void *unused)
{
    ObjectNodeHeader *object;
    TrackedSpriteEffect *fields;

    object = allocate_list_node(0x110, &owner->next);
    if (object != NULL) {
        object->update_callback = retire_effect_when_owner_or_value_ends;
        register_node(object, traverse_nodes_and_render_unflagged);
        fields = NODE_BODY(object);
        fields->owner = owner;
        fields->frame_table_slot = frame_table_slot;
        if (mode != 0) {
            fields->mode_value = 0x7F80;
        } else {
            fields->mode_value = 0x7FC0;
        }
        fields->mode = mode;
    }
    return object;
}


extern ObjectNodeHeader *active_node_list_head;

/* Remove the first active tracked effect attached to this owner. */
void retire_tracked_effect_by_id(ObjectNodeHeader *owner) {
    ObjectNodeHeader *node;

    node = active_node_list_head;
    if (node != NULL) {
        do {
            TrackedSpriteEffect *effect = NODE_BODY(node);
            if ((node->update_callback == retire_effect_when_owner_or_value_ends) && (effect->owner == owner)) {
                u16 nodeFlags = node->flags;
                s32 sharedFlags = object_flag_block.flags;

                node->flags = nodeFlags | 0x8000;
                object_flag_block.flags = sharedFlags | 0x8000;
                return;
            }
            node = node->next;
        } while (node != NULL);
    }
}

/* Mark completion when the referenced object is flagged or the tracked value is zero. */
void retire_effect_when_owner_or_value_ends(TrackedSpriteEffect *effect)
{
    if ((effect->owner->flags & NODE_REMOVE) || *effect->frame_table_slot == 0) {
        NODE_MARK_REMOVE(effect);
    }
}
