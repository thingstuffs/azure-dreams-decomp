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
/* One native TU; source order follows the complete ledger cohort. */
#include "dungeon/effect/screen/menu.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "dungeon/item/familiar_restore_sprite_data.h"
#include "shared/game_work.h"
#include "dungeon/effect/screen.h"
#include "dungeon/menu.h"
#include "slus/menu_effect_sprite_entries.h"
#include "dungeon/player.h"
#include "dungeon/effect.h"
#include "dungeon/item.h"
#include "dungeon/item/position.h"
#include "dungeon/data.h"
#include "dungeon/globals.h"

extern s32 register_node(); /* K&R: argument 1 includes allocator results held in generated body views; the typed node-header prototype warns at those calls. */

typedef struct {
    u8 next_addr[3];
    u8 type;
    u32 command;
    u16 x;
    s16 y;
    u32 wordC;
} DungeonPacket;

extern void SetDrawArea(void *, void *);
extern void AddPrim(void *, void *, ...);
struct DungeonPosition;
extern void draw_textured_ellipse_segments(struct DungeonPosition *position, struct DungeonParameters *parameters, s32 draw_order, s32 blend_mode);

/* Draw at the rectangle center and optionally emit a filled rectangle. */
void draw_textured_ellipse(void *draw_value, GpuRect *rect, u16 fill_rect, u16 draw_mode) {
    GpuContext *initial_state;
    GpuContext *active_state;
    GpuContext **state_slot = &g_game_work.draw_buffer;
    u32 *draw_list;
    u8 *command_cursor;
    DungeonPacket *fill_packet;
    s16 center[2];
    s32 center_y;
    s32 packet_y;
    s16 offset_y;

    initial_state = g_game_work.draw_buffer;
    offset_y = initial_state != upper_draw_context ? 1 : 0;
    command_cursor = initial_state->packetCursor;
    draw_list = &initial_state->orderTag[528];
    initial_state->packetCursor = command_cursor + 0xC;
    SetDrawArea(command_cursor, &g_game_work.draw_buffer->draw.clip);
    AddPrim(draw_list, command_cursor);

    center[0] = rect->x + ((s32)(rect->data.half.z << 0x10) >> 0x11);
    center_y = (s32)rect->y + ((s32)(rect->data.half.w << 0x10) >> 0x11);
    if (offset_y) {
        center_y -= 0xE0;
    }
    center[1] = center_y;
    draw_textured_ellipse_segments(center, draw_value, draw_list, draw_mode & 0xFFFF);

    if ((fill_rect & 0xFFFF) != 0) {
        active_state = g_game_work.draw_buffer;
        fill_packet = active_state->packetCursor;
        active_state->packetCursor = (u8 *)fill_packet + 0x10;
        fill_packet->command = 0x60000000;
        fill_packet->type = 3;
        fill_packet->x = rect->x;
        packet_y = rect->y;
        if (offset_y) {
            packet_y -= 0xE0;
        }
        fill_packet->y = packet_y;
        fill_packet->wordC = rect->data.word4;
        AddPrim(draw_list, (u8 *)fill_packet);
    }

    active_state = *state_slot;
    command_cursor = active_state->packetCursor;
    active_state->packetCursor = command_cursor + 0xC;
    SetDrawArea(command_cursor, rect);
    AddPrim(draw_list, command_cursor);
}

typedef struct DungeonPosition
{
    u16 x;
    u16 y;
}
DungeonPosition;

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
    union { s32 xy; struct { u16 x; u16 y; } v; } cur;
    u16 cur_z;
}
EllipseWork;
extern s32 rsin(s32, ...);
extern s32 rcos(s32, ...);
extern void AddPrim(void *, void *, ...);
extern void SetPolyGT4(u8 *);
/* Emit textured ellipse segments around the given position. */
void draw_textured_ellipse_segments(DungeonPosition *position, DungeonParameters *parameters, s32 draw_order, s32 blend_mode)
{
    EllipseWork *scratchpad;
    u8 *cursor;
    u8 *packet_code;
    s32 blend_setting;
    s32 segment;
    s32 outer_color2;
    s32 angle_step;
    s32 trig_value;
    s32 center_u;
    s32 center_v;
    s32 texture_page;
    s32 center_xy;
    s32 outer_color3;
    s32 offset;
    u8 *quad_packet;
    s32 packet_order;
    s32 scratch;
    GpuContext **state_slot;
    packet_order = (s32)(unsigned long)(((u8 *)(&g_game_work)) - 0x3160);
    cursor = (*((GpuContext **) (((u8 *)(unsigned long)packet_order) + 0x3160)))->packetCursor;
    scratchpad = (EllipseWork *) 0x1F800000;
    scratchpad->prev_z = 0;
    scratchpad->cur_z = 0;
    offset = parameters->x2;
    scratchpad->cur.v.x = position->x + offset;
    scratchpad->cur.v.y = position->y;
    scratchpad->tex_u = parameters->x0;
    scratchpad->tex_v = parameters->y0;
    scratchpad->tex_w = parameters->x1;
    scratchpad->tex_h = parameters->y1;
    segment = 0;
    if (segment < (parameters->count)) {
        blend_setting = blend_mode & 0xFFFF;
        packet_code = cursor + 7;
        angle_step = segment;
loop_0:
        {
            state_slot = &g_game_work.draw_buffer;
            scratchpad->prev = scratchpad->cur.xy;
            center_u = (u8)scratchpad->tex_u
                + (scratchpad->tex_w >> 1);
            *((packet_code + 17)) = center_u;
            *((packet_code + 5)) = center_u;
            center_v = (u8)scratchpad->tex_v
                + (scratchpad->tex_h >> 1);
            *((packet_code + 18)) = center_v;
            *((packet_code + 6)) = center_v;
            trig_value = rcos(angle_step / parameters->count);
            segment += 1;
            {
                offset = scratchpad->tex_w;
                scratch = offset * trig_value;
                offset = scratch >> 13;
                *((packet_code + 41)) =
                    (*((packet_code + 5))) + offset;
            }
            trig_value = rsin(angle_step / parameters->count);
            angle_step += 0x1000;
            {
                offset = scratchpad->tex_h;
                scratch = offset * trig_value;
                offset = scratch >> 13;
                *((packet_code + 42)) =
                    (*((packet_code + 6))) + offset;
            }
            trig_value = rcos(angle_step / parameters->count);
            {
                offset = parameters->x2;
                scratch = offset * trig_value;
                offset = scratch >> 12;
                scratchpad->cur.v.x = position->x + offset;
            }
            trig_value = rsin(angle_step / (parameters->count));
            {
                offset = parameters->y2;
                scratch = offset * trig_value;
                offset = scratch >> 12;
                scratchpad->cur.v.y = position->y + offset;
            }
            center_xy = *((s32 *) (((u8 *) position) + 0));
            *((s32 *) (packet_code + 13)) = center_xy;
            *((s32 *) (packet_code + 1)) = center_xy;
            *((s32 *) (packet_code + 25)) =
                scratchpad->cur.xy;
            *((s32 *) (packet_code + 37)) = scratchpad->prev;
            trig_value = rcos(angle_step / parameters->count);
            {
                offset = scratchpad->tex_w;
                scratch = offset * trig_value;
                offset = scratch >> 13;
                *((packet_code + 29)) = (*((packet_code + 5))) + offset;
            }
            trig_value = rsin(angle_step / parameters->count);
            {
                offset = scratchpad->tex_h;
                scratch = offset * trig_value;
                offset = scratch >> 13;
                *((packet_code + 30)) = (*((packet_code + 6))) + offset;
            }
            *((u16 *) (packet_code + 7)) = parameters->texture;
            texture_page = parameters->flags;
            *((u16 *) (packet_code + 19)) = texture_page;
            if (blend_setting != 0) {
                *((u16 *) (packet_code + 19)) = (texture_page & 0xFF9F) | ((blend_setting - 1) << 5);
            }
            *((s32 *) (((packet_code - 3)) + 0)) = parameters->center_color.word;
            *((s32 *) (packet_code + 9)) = parameters->center_color.word;
            outer_color2 = parameters->outer_color.word;
            *((s32 *) (packet_code + 21)) = outer_color2;
            quad_packet = cursor;
            outer_color3 = parameters->outer_color.word;
            *((s32 *) (packet_code + 33)) = outer_color3;
            SetPolyGT4(quad_packet);
            if (blend_setting != 0) {
                *((packet_code + 0)) |= 2;
                packet_order = draw_order;
            } else {
                packet_order = draw_order;
            }
            AddPrim(packet_order, cursor);
            packet_code += 52;
            cursor += 52;
        }
        if (segment < parameters->count)
            goto loop_0;
    }
    (*state_slot)->packetCursor = cursor;
}
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct ShortVec {
    s16 x;
    s16 y;
    s16 z;
} ShortVec;

extern s32 *actor_direction_sprites;

extern void *resolve_record_orientation_or_fallback(void *, void *, ShortVec *, s16);
typedef struct FuncInput {
    u16 x;
    u16 y;
    u16 z;
} FuncInput;




typedef struct S_800B8830_9 {
    u8 pad_00[0x14A0];
    s32 unk_14A0;
} S_800B8830_9;   /* flags_page in update_arcing_effect */

/* Follows the source position, then moves along an arc to the target and marks completion. */
void update_arcing_effect(ArcingEffectBody *motion, ObjectPosition *coords, SpriteFrameState *render) {
    ObjectNodeHeader *owner_node;
    ShortVec delta;
    s32 target_pos[3];
    FuncInput current_pos;
    s16 state;
    s16 one;
    SpriteFrameState *source;
    ObjectPosition *pos_record;
    s32 curve;
    u16 render_flags;
    u16 counter;

    one = 1;
    state = motion->phase;
    switch (state) {
    case 0:
        render->color.c.r = render->color.c.g = render->color.c.b = 0x80;
        render_flags = render->flags;
        render->scale_x = render->scale_y = 0x1000;
        render->flags = render_flags | 0xC;
        register_node(NODE_HEADER(motion), project_sprite_chain);
        motion->phase = (s16)((u16)motion->phase + 1);
                /* fallthrough */
    case 1:
        source = motion->source_node->sprite;
        if ((source->flags & 0x8000) ||
            resolve_record_orientation_or_fallback(source->source, source, &delta, 0) != NULL) {
            u16 source_z;

            pos_record = motion->source_node->position;
            coords->x.w.i = pos_record->x.w.i;
            coords->y.w.i = pos_record->y.w.i;
            source_z = pos_record->z.w.i;
            coords->z.w.i = source_z;

            if (!(source->flags & 0x8000)) {
                u16 offset_z;

                coords->x.w.i += (u16)delta.x;
                coords->y.w.i += (u16)delta.y;
                offset_z = coords->z.w.i + (u16)delta.z;
                coords->z.w.i = offset_z;
            } else {
                coords->z.w.i = source_z - 0x20;
            }
        }

        if (*motion->launch_flags & 0x80) {
            motion->arc_steps = 9;
            motion->phase = (s16)((u16)motion->phase + 1);
        }
        break;
    case 2:
    {
        void *entry;
        unsigned long entry_addr;
        s32 start_x;
        s32 start_y;
        s32 start_z;

        pos_record = motion->target_node->position;
        start_x = coords->x.w.i;
        start_y = coords->y.w.i;
        start_z = coords->z.w.i;
        target_pos[0] = pos_record->x.v;
        target_pos[1] = pos_record->y.v;
        target_pos[2] = (motion->target_height - 0x50) << 16;

        entry_addr = ((g_game_work.view.camera_rotation.parts.viewAngle +
                  primary_actor_record->facing + 0x100) >> 7) & 0x1C;
        entry_addr += (unsigned long)actor_direction_sprites;
        entry = (void *)(unsigned long)(u32)*(s32 *)entry_addr;
        if (resolve_record_orientation_or_fallback(entry, motion->target_node->sprite, &delta, 0) != NULL) {
            target_pos[0] += (s32)delta.x << 16;
            target_pos[1] += (s32)delta.y << 16;
            target_pos[2] += (s32)delta.z << 16;
        }

        coords->x.v += (target_pos[0] - coords->x.v) / motion->arc_steps;
        coords->y.v += (target_pos[1] - coords->y.v) / motion->arc_steps;
        curve = rsin(motion->arc_steps * 170);
        coords->z.v +=
            (target_pos[2] - coords->z.v) / motion->arc_steps - (curve << 7);

        current_pos.x = coords->x.w.i;
        current_pos.y = coords->y.w.i;
        current_pos.z = coords->z.w.i;
        owner_node = NODE_HEADER(motion);
        create_attenuating_moving_effect(&owner_node->next, start_x, start_y, start_z, &current_pos,
                      motion->trail_source, 4, 0x1000, one);

        counter = (u16)motion->arc_steps - 1;
        motion->arc_steps = (s16)counter;
        if ((s16)counter > 0) {
            break;
        }

        coords->x.v = target_pos[0];
        coords->y.v = target_pos[1];
        coords->z.v = target_pos[2];
        spawn_blinking_sprite_flash(coords->x.w.i, coords->y.w.i, coords->z.w.i);
        {
            S_800B8830_9 *flags_page;
            s32 final_flags;
            u16 object_flags;

            object_flags = NODE_HEADER(motion)->flags;
            flags_page = (void *)0x80080000;
            object_flags |= 0x8000;
            NODE_HEADER(motion)->flags = object_flags;
            counter = (u16)motion->phase;
            final_flags = flags_page->unk_14A0;
            counter += 1;
            final_flags |= 0x8000;
            motion->phase = (s16)counter;
            flags_page->unk_14A0 = final_flags;
        }
        return;
    }
    default:
        break;
    }
    motion->unk_28++;
}
#include "shared/dungeon_status.h"

extern SpritePartCommand D_800DF2F8[];
extern DungeonParameters D_800DF334;

/* Create an object with default child and tail data when none are supplied. */
void create_timed_model_effect(ObjectNodeHeader *owner, u16 *context, SpritePartCommand *child_data, SpritePartCommand *tail_data)
{
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    ObjectNodeHeader *descriptor;
    ArcingEffectBody *motion;
    ActorRecord *header;

    {
        u8 *call_page;
        s32 kind;

        call_page = (u8 *)0x80080000;
        kind = 0x12;
        object = allocate_list_node(kind, &scene_object_list_anchor.next);
    }
    if (object != 0) {
        sprite = object->sprite;
        object->update_callback = update_arcing_effect;

        if (child_data != 0) {
            sprite->source = child_data;
        } else {
            sprite->source = D_800DF2F8;
        }

        sprite->tpage_abr = 0x60;
        motion = NODE_BODY(object);

        if (tail_data != 0) {
            motion->trail_source = tail_data;
        } else {
            u8 *fallback;

            fallback = (u8 *)((unsigned long)&D_800DF334 - 0x3C);
            motion->trail_source = (SpritePartCommand *)fallback;
        }
        descriptor = &scene_object_list_anchor;
        header = primary_actor_record;
        motion->source_node = owner;
        motion->target_node = descriptor;
        motion->target_height = header->ground_height;
        motion->launch_flags = context;
    }
}

/* Count down the effect, alternating its shade until marking it finished. */
void update_blinking_sprite_flash(BlinkingFlashBody *state, ObjectPosition *unused, SpriteFrameState *primitive) {
    s32 ticks_left;

    ticks_left = state->ticks_left - 1;
    state->ticks_left = (u16) ticks_left;
    if (((ticks_left << 16) >> 16) <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    if (ticks_left & 1) {
        s8 shade = (s8) ((((ticks_left << 16) >> 16) << 3) | 0x20);
        primitive->color.c.r = shade;
        primitive->color.c.b = shade;
        primitive->color.c.g = shade;
        return;
    }
    primitive->color.word = 0x00101010;
}
#include "m2c_compat.h"


extern void update_blinking_sprite_flash(BlinkingFlashBody *state, ObjectPosition *unused, SpriteFrameState *primitive);

/* Create and initialize an effect at the given position. */
void spawn_blinking_sprite_flash(s16 x, s16 y, s16 z) {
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
        sprite->scale_y = 0x800;
        sprite->scale_x = 0x800;
        sprite->flags = (u16) (sprite->flags | 0xC);
        flash = NODE_BODY(effect);
        flash->ticks_left = 6;
    }
}

/* Attenuates an effect and sets object and global flags when its byte level reaches zero. */
void attenuate_effect_scale_and_brightness(AttenuatingTrailBody *object, ObjectPosition *unused, SpriteFrameState *effect) {
    u16 magnitude;
    u8 level;
    ObjectFlagBlock *state_flags = &object_flag_block;

    magnitude = effect->scale_y;
    magnitude = magnitude - ((magnitude * object->decay_rate) / 24);
    effect->scale_y = magnitude;
    effect->scale_x = magnitude;
    level = effect->color.c.b - (object->decay_rate * 8);
    effect->color.c.b = level;
    effect->color.c.g = level;
    effect->color.c.r = level;
    if (!(level & 0xFF)) {
        NODE_HEADER(object)->flags = (u16)(NODE_HEADER(object)->flags | NODE_REMOVE);
        state_flags->flags = state_flags->flags | 0x8000;
    }
}

/* cfail-repair: tf7-phase1-cache-v3 */

typedef struct {
    u8 pad0[2];
    u16 start_x;
    u8 pad4[2];
    u16 start_y;
    u8 pad8[2];
    u16 start_z;
    u8 padC[2];
    s16 end_x;
    s16 unk10;
    s16 end_y;
    s16 unk14;
    s16 end_z;
} FuncChild;

/* Allocate and initialize a type-0x12 object with child and metadata values. */
void create_attenuating_moving_effect(ObjectNodeHeader **alloc_arg, s32 child_x, s32 child_y, s32 child_z,
                   FuncInput *input, SpritePartCommand *trail_source, s16 step_count, s32 range_value, s16 object_tag) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    AttenuatingTrailBody *trail;
    FuncChild *child;
    u16 input_z;
    s32 signed_count;

    object = allocate_list_node(0x12, alloc_arg);
    if (object != NULL) {
        object->update_callback = attenuate_effect_scale_and_brightness;
        register_node(object, draw_linked_segment_aligned_quads);
        child = (FuncChild *)object->position;
        child->start_x = input->x;
        child->start_y = input->y;
        input_z = input->z;
        child->end_x = child_x;
        child->end_y = child_y;
        child->end_z = child_z;
        child->start_z = input_z;
        sprite = object->sprite;
        sprite->source = trail_source;
        sprite->scale_y = range_value;
        sprite->scale_x = range_value;
        sprite->color.word = 0x808080;
        signed_count = ((s32) step_count << 16) >> 16;
        if (signed_count != 0) {
            sprite->tpage_abr = (s16) ((signed_count - 1) << 5);
            sprite->flags = (u16) (sprite->flags | 0xC);
        }
        trail = NODE_BODY(object);
        trail->decay_rate = object_tag;
    }
}

typedef struct Position {
    u16 x;
    s16 y;
} Position;

typedef struct {
    u8 pad0[3];
    u8 size;
    u32 code;
    u16 x;
    s16 y;
    u32 data;
} Packet;

extern void AddPrim(void *, void *, ...);
extern void SetDrawArea(void *, void *);
extern void draw_transformed_sprite_parts(void *position, void *context, unsigned long bucket_address, s16 draw_mode);
/* Queue a clipped sprite with an optional black background, adjusting Y for the active buffer. */
void draw_transformed_sprite_with_clip_rect(void *sprite, Position *clip_rect, Position *screen_pos, s32 clear_bg, s16 draw_flags)
{
    Position draw_pos;
    GpuContext *context;
    void *draw_context;
    u32 *ordering_table;
    Packet *area_packet;
    u16 saved_clear_bg;
    s16 shift_y;
    s32 y;

    context = g_game_work.draw_buffer;
    saved_clear_bg = clear_bg;
    shift_y = context != upper_draw_context;
    area_packet = context->packetCursor;
    ordering_table = &context->orderTag[528];
    context->packetCursor = (u8 *)area_packet + 0xC;
    draw_context = g_game_work.draw_buffer;
    SetDrawArea(area_packet, draw_context);
    AddPrim(ordering_table, area_packet);

    draw_pos.x = screen_pos->x;
    y = screen_pos->y;
    {
        GpuContext **context_slot;

        if (shift_y) {
            y -= 0xE0;
        }
        context_slot = &g_game_work.draw_buffer;
        draw_pos.y = y;
        draw_transformed_sprite_parts(&draw_pos, sprite, (unsigned long)ordering_table, draw_flags);

        if ((u16)saved_clear_bg != 0) {
            Packet *clear_packet;

            context = *context_slot;
            clear_packet = context->packetCursor;
            context->packetCursor = (u8 *)clear_packet + 0x10;
            clear_packet->code = 0x60000000;
            clear_packet->size = 3;
            clear_packet->x = clip_rect->x;
            y = clip_rect->y;
            if (shift_y) {
                y -= 0xE0;
            }
            clear_packet->y = y;
            clear_packet->data = *(u32 *)((u8 *)clip_rect + 4);
            AddPrim(ordering_table, clear_packet);
        }

        context = *context_slot;
        area_packet = context->packetCursor;
        context->packetCursor = (u8 *)area_packet + 0xC;
        SetDrawArea(area_packet, clip_rect);
        AddPrim(ordering_table, area_packet);
    }
}


void PushMatrix(void);
extern void PopMatrix(void);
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
    SpritePartCallback callback;
    SpriteQuadScratch *scratch = (SpriteQuadScratch *)0x1F800000;
    SpriteFrameState *sprite = NODE_HEADER(context)->sprite;
    ObjectPosition *callback_arg = NODE_HEADER(context)->position;
    s16 saved_mode = draw_mode;
    GpuContext *root = g_game_work.draw_buffer;
    SpritePartCommand *part = sprite->source;
    GpuContext **global_slot = ((GpuContext * *)(&g_game_work));
    SpritePartQuad *packet;
    s32 mode_bits;
    s32 extent;
    u8 edge_byte;
    s32 tex_result;
    s32 y_component;

    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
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

    {
        u16 *input = position;
        s32 x;
        s32 y;
        s32 raw_x;
        s32 raw_y;
        s32 x_component;

        raw_x = input[0];
        scratch->position.vx = raw_x;
        raw_y = input[1];
        x = (s16)raw_x;
        scratch->position.vy = raw_y;
        x_component = sprite->scale_x;
        y = (s16)raw_y;
        scratch->input.vx = x_component;
        y_component = sprite->scale_y;
        x_component = 0x1000;
        scratch->input.vz = x_component;
        scratch->input.vy = y_component;
        x_component = sprite->offset_x;
        scratch->extent_x = x_component;
        x_component = (s16)x_component;
        y_component = sprite->offset_y;
        x += x_component;
        scratch->translation.vx = x;
        scratch->translation.vz = 0;
        scratch->extent_y = y_component;
        y_component <<= 16;
        y_component >>= 16;
        y += y_component;
        scratch->translation.vy = y;
        TransMatrix(&scratch->matrix_50, &scratch->translation,
                      x, y);
        RotMatrix(&sprite->angle_x, &scratch->matrix_50);
        ScaleMatrix(&scratch->matrix_50, &scratch->input);
        SetRotMatrix(&scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);
        scratch->sprite_flags = sprite->flags;
    }

    do {
        scratch = (SpriteQuadScratch *)0x1F800000;
        if (!(part->flags & 0x20)) {
            s32 edge;
            s16 edge1;
            s16 edge2;
            scratch->uv_u_start = part->data.texture.u0;
            scratch->uv_v_start = part->data.texture.v0;
            scratch->uv_u_extent = part->data.texture.width;
            scratch->uv_v_extent = part->data.texture.height;

            {
                if (((part->flags ^ scratch->sprite_flags) & 1) != 0) {

                    edge_byte = part->offset_x;
                    y_component = scratch->extent_x;
                    extent = (u16)scratch->uv_u_extent;
                    edge1 = (s8)edge_byte;
                    edge1 = -edge1 - y_component;
                    scratch->vertices[2].vx = edge1;
                    scratch->vertices[0].vx = edge1;
                    edge1 -= extent;
                    scratch->vertices[3].vx = edge1;
                    scratch->vertices[1].vx = edge1;
                } else {

                    edge_byte = part->offset_x;
                    y_component = scratch->extent_x;
                    extent = (u16)scratch->uv_u_extent;
                    edge1 = (s8)edge_byte;
                    edge1 -= y_component;
                    scratch->vertices[2].vx = edge1;
                    scratch->vertices[0].vx = edge1;
                    edge1 += extent;
                    scratch->vertices[3].vx = edge1;
                    scratch->vertices[1].vx = edge1;
                }
            }

            {
                if (((part->flags ^ scratch->sprite_flags) & 2) != 0) {

                    edge_byte = part->offset_y;
                    y_component = scratch->extent_y;
                    extent = (u16)scratch->uv_v_extent;
                    edge2 = (s8)edge_byte;
                    edge2 = -edge2 - y_component;
                    scratch->vertices[1].vy = edge2;
                    scratch->vertices[0].vy = edge2;
                    edge2 -= extent;
                    scratch->vertices[3].vy = edge2;
                    scratch->vertices[2].vy = edge2;
                } else {

                    edge_byte = part->offset_y;
                    y_component = scratch->extent_y;
                    extent = (u16)scratch->uv_v_extent;
                    edge2 = (s8)edge_byte;
                    edge2 -= y_component;
                    scratch->vertices[1].vy = edge2;
                    scratch->vertices[0].vy = edge2;
                    edge2 += extent;
                    scratch->vertices[3].vy = edge2;
                    scratch->vertices[2].vy = edge2;
                }
            }

            func_80065320(&scratch->vertices[0], &scratch->rotated[0], &scratch->gte_flag);
            func_80065320(&scratch->vertices[1], &scratch->rotated[1], &scratch->gte_flag);
            func_80065320(&scratch->vertices[2], &scratch->rotated[2], &scratch->gte_flag);
            func_80065320(&scratch->vertices[3], &scratch->rotated[3], &scratch->gte_flag);

            {
                s32 vertex_xy;

                /* BYTES: Transfer each transformed XY pair as one word. */
                vertex_xy = *(s32 *)&scratch->rotated[0].vx;
                packet->vertex[0].xy.word = vertex_xy;
                vertex_xy = *(s32 *)&scratch->rotated[1].vx;
                packet->vertex[1].xy.word = vertex_xy;
                vertex_xy = *(s32 *)&scratch->rotated[2].vx;
                packet->vertex[2].xy.word = vertex_xy;
#if defined(__mips__)
                /* BYTES: Reuse the incoming address value for the last packed XY word. */
                bucket_address = *(s32 *)&scratch->rotated[3].vx;
                vertex_xy = 9;
                packet->tag.bytes.length = vertex_xy;
                packet->vertex[3].xy.word = bucket_address;
#else
                {
                    s32 last_vertex_xy = *(s32 *)&scratch->rotated[3].vx;
                    packet->tag.bytes.length = 9;
                    packet->vertex[3].xy.word = last_vertex_xy;
                }
#endif
            }

            {
                s32 tex_extent;

                tex_extent = scratch->uv_u_extent;
                y_component = scratch->uv_u_start;
                tex_extent -= 1;
                tex_result = tex_extent + y_component;
                scratch->uv_u_extent = tex_result;
                if (tex_result & 0x100) {
                    tex_extent = tex_result - 1;
                    scratch->uv_u_extent = tex_extent;
                }
            }
            {
                s32 tex_extent;

                tex_extent = scratch->uv_v_extent;
                y_component = scratch->uv_v_start;
                tex_extent -= 1;
                tex_result = tex_extent + y_component;
                scratch->uv_v_extent = tex_result;
                if (tex_result & 0x100) {
                    tex_extent = tex_result - 1;
                    scratch->uv_v_extent = tex_extent;
                }
            }

            scratch->uv_v_extent <<= 8;
            scratch->uv_v_start <<= 8;

            {
                s32 clut;
                s32 clut_offset = sprite->clut;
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
            }

            packet->vertex[0].uv.pair = scratch->uv_v_start + scratch->uv_u_start;
            packet->vertex[1].uv.pair = scratch->uv_v_start + scratch->uv_u_extent;

            {
                s32 page_input;
                s32 page_offset = sprite->tpage_abr;
                if (page_offset != 0) {
                    page_input = part->tpage;
                    page_input &= 0xFF9F;
                    edge = page_offset + page_input;
                } else {
                    edge = part->tpage;
                }
                packet->vertex[1].uv.bytes.attr = edge;
            }
            {
                s16 edge_work;
                s32 uv_work;
                s32 uv_work_2;
                u16 right_u;
                s32 left_x;

                edge_work = scratch->uv_v_extent;
                uv_work = (u16)scratch->uv_u_start;
                left_x = packet->vertex[0].xy.parts.x;
                edge_work |= uv_work;
                packet->vertex[2].uv.pair = edge_work;
                uv_work_2 = (u16)scratch->uv_v_extent;
                right_u = scratch->uv_u_extent;
                edge_work = packet->vertex[3].xy.parts.x;
                uv_work_2 |= right_u;
                edge_work = edge_work < left_x;
                packet->vertex[3].uv.pair = uv_work_2;
                if (edge_work != 0) {
                    uv_work = packet->vertex[3].uv.bytes.u;
                    edge_work = uv_work + 0xFF;
                    packet->vertex[3].uv.bytes.u = edge_work;
                    packet->vertex[1].uv.bytes.u = uv_work;
                }
            }
            {
                s32 bottom_y;
                s32 top_y;
                top_y = packet->vertex[0].xy.parts.y;
                bottom_y = packet->vertex[3].xy.parts.y;
                if (bottom_y < top_y) {
                    top_y = packet->vertex[3].uv.bytes.v;
                    bottom_y = top_y + 0xFF;
                    packet->vertex[3].uv.bytes.v = bottom_y;
                    packet->vertex[2].uv.bytes.v = top_y;
                }
            }

            {
                s32 part_code = part->code;
                s32 draw_code;
                s32 draw_flags;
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
            }

            {
                u8 *draw_packet;
                s32 color_code;
                color_code = sprite->color.word;
                draw_packet = (u8 *)packet;
                packet->color = color_code;
                AddPrim(scratch->ordering_table, draw_packet);
                packet++;

            }
        } else {
            callback = part->data.callback;
            if (callback != 0) {
                register s32 callback_result;
                callback_result = (s32)(unsigned long)callback(context, callback_arg, sprite, part, packet);
                if (callback_result > 0) {
                    u32 cached_base = 0x80000000;
                    part = (SpritePartCommand *)(unsigned long)(callback_result | cached_base);
                } else {
                    packet = (SpritePartQuad *)(unsigned long)callback_result;
                }
            }
        }

        if ((s8)part++->flags < 0) {
            break;
        }
    } while (1);
    {
        s32 end_mode_bits = saved_mode << 16;
        if (end_mode_bits != 0) {
            SetPriority(packet, 0, 1);
            AddPrim(scratch->ordering_table, packet);
            packet = (SpritePartQuad *)((u8 *)packet + 12);
        }
    }
    PopMatrix();
    (*global_slot)->packetCursor = packet;
    return;
}


/* Updates a target marker's position, scale, color, and rotation. */
void update_familiar_selection_marker(FamiliarMarkerWork *state, ObjectPosition *position_arg, SpriteFrameState *marker_arg) {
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
        if (marker_arg->scale_x < 0x1000) {
            u16 next_scale = marker_arg->scale_y + 0x200;
            marker_arg->scale_y = next_scale;
            marker_arg->scale_x = next_scale;
            if (next_scale >= 0x1001) {
                marker_arg->scale_y = 0x1000;
                marker_arg->scale_x = 0x1000;
            }
        }
    } else {
        s16 frames_left = state->frames_left;
        if (frames_left != 0) {
            u16 scale = marker_arg->scale_y;
            u16 next_scale = (u16)((s32)scale - (s32)scale / frames_left);
            marker_arg->scale_y = next_scale;
            marker_arg->scale_x = next_scale;
        } else {
            marker_arg->scale_y = 0;
            marker_arg->scale_x = 0;
        }
    }

    {
        ActorRecord *tracked_target = *state->target;
        if (tracked_target == 0) {
            marker_arg->color.word = 0x808080;
        } else if (tracked_target == dungeon_actor_ring_anchor->unk_AC.address) {
            marker_arg->color.word = 0x101080;
        } else {
            marker_arg->color.word = 0x801010;
        }
    }
    target = screen_effect_target[0];
    target_pos = NODE_HEADER(target)->position;
    if (state->frames_left != 0) {
        position_arg->x.v = position_arg->x.v + (target_pos->x.v
            - position_arg->x.v) / state->frames_left;
        position_arg->y.v = position_arg->y.v + (target_pos->y.v
            - position_arg->y.v) / state->frames_left;
        position_arg->z.v = position_arg->z.v + (((s32)(target->ground_height
            - position_arg->z.w.i)) << 16) / state->frames_left;
        {
            s16 frames_left = state->frames_left - 1;
            state->frames_left = frames_left;
            if (frames_left == 0) {
                if (state->phase == 0) {
                    position_arg->x.w.i = (u16)target_pos->x.w.i;
                    position_arg->y.w.i = (u16)target_pos->y.w.i;
                    position_arg->z.w.i = target->ground_height;
                } else {
                    NODE_HEADER(state)->flags = NODE_HEADER(state)->flags | 0x8000;
                    g_dungeon_status.active_actor = 0;
                    object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
                }
            }
        }
    }
    marker_arg->angle_z = marker_arg->angle_z + 0x40;
    advance_sprite_animation_and_textures(marker_arg);
}
#include "shared/entity_objects.h"

/* Creates and initializes a display object attached to the entity. */
void *create_familiar_selection_marker(ActorRecord **entity_ref) {
    ObjectNodeHeader *object;
    ObjectPosition *transform;
    SpriteFrameState *sprite;
    FamiliarMarkerWork *owner_data;

    object = allocate_list_node(18, &scene_object_list_anchor.next);
    if (object != 0) {
        owner_data = NODE_BODY(object);
        register_node(object, draw_linked_sprites_clipped);
        object->update_callback = update_familiar_selection_marker;

        transform = object->position;
        sprite = object->sprite;
        transform->x.w.i = view_reference_entity.x.w.i;
        transform->y.w.i = view_reference_entity.y.w.i;
        transform->z.w.i = (*entity_ref)->ground_height;
        select_record_entry_and_value(sprite, menu_effect_sprite_entries, 0);

        {
            u32 color;
            u16 flags;

            color = 0x2c808080;
            sprite->scale_y = 256;
            sprite->scale_x = 256;
            sprite->tpage_abr = 32;
            flags = sprite->flags;
            sprite->color.word = color;
            sprite->depth_bias = 4;
            sprite->flags = flags | 0xC;
            owner_data->frames_left = 4;
            owner_data->target = entity_ref;

            g_dungeon_status.active_actor = object;
            select_nearby_target_and_initialize_slot(object, transform, 8, camera_depth_target[0]);
        }
    }

    return object;
}
#include "shared/entity_height_offsets.h"
extern u8 D_800E0000[];
extern u8 resident_globals_page[];

extern s32 rsin(s32, ...);
extern s32 rcos(s32, ...);

/* Updates entity selection, interpolates its position, and animates the rendered output. */
void update_item_target_marker(ItemTargetMarkerBody *work, ObjectPosition *out, SpriteFrameState *render_arg)
{
    register SpriteFrameState *render;
    GameWork *controls;
    u8 *counter_base_2;
    s32 result;
    s32 height_step;
    s32 trig_value;
    u32 input;
    ActorRecord *entity;

    render = render_arg;
    controls = &g_game_work;

    {
        ActorRecord **node;
        ObjectPosition *target_pos;
        node = work->target;
        target_pos = NODE_HEADER(*node)->position;
        if (work->timer != 0) {
            work->target_x.v += (target_pos->x.v - work->target_x.v) / work->timer;
            work->target_y.v += (target_pos->y.v - work->target_y.v) / work->timer;
            if ((work->mode) != 2) {
                ActorRecord **height_base;
                s32 current_height;
                trig_value = rsin(work->timer << 8);
                height_base = work->target;
                current_height = work->height.v;
                entity = (*height_base);
                height_step = (target_pos->z.v - ((s32)entity_height_offsets[entity->species] << 16) - current_height) / work->timer;
                height_step -= (trig_value * work->timer) << 6;
                work->height.v += height_step;
                if ((*work->target)->flags1C & 0x80000) {
                    work->height.w.i -= 0x80;
                }
            } else {
                work->height.v += (((s32)(*work->target)->ground_height << 16) - work->height.v) / work->timer;
            }
        }

        if (--work->timer <= 0) {
            work->target_x.v = target_pos->x.v;
            work->target_y.v = target_pos->y.v;
            if (work->mode != 2) {
                ActorRecord **height_base;
                s32 target_height;
                u8 species;
                height_base = work->target;
                entity = (*height_base);
                species = entity->species;
                target_height = entity->ground_height;
                target_height -= entity_height_offsets[species];
                if (entity->flags1C & 0x40000) {
                    target_height -= 0x40;
                }
                work->height.w.i = target_height;
                if ((*work->target)->flags1C & 0x80000) {
                    work->height.w.i = target_height - 0x80;
                }
            } else {
                work->height.w.i = (*work->target)->ground_height;
            }
            work->timer = 0;
        }
    }

    if (work->state == 0) {
        if (work->timer == 0) {
            if ((((u32)controls->pressed_buttons) & 2) != 0) {
                u8 *status_page;
                s32 new_timer;
                ActorRecord *object;
                ActorRecord *left;
                left = (dungeon_actor_ring_anchor)->unk_AC.address;
                if (is_selectable_menu_target(left)) {
                    status_page = resident_globals_page;
                    if ((*(ActorRecord **)(status_page + 0x14A8))->unk_AC.address != (*work->target)) {
                        new_timer = 8;
                        object = dungeon_actor_ring_anchor;
                        work->timer = new_timer;
                        work->target = (ActorRecord **)&object->unk_AC.address;
                        if (work->mode == 2) {
                            render->color.word = 0x00101080;
                        }
                    }
                }
            }
            if ((((u32)controls->pressed_buttons) & 1) != 0) {
                u8 *status_page;
                s32 new_timer;
                ActorRecord *object;
                ActorRecord *right;
                right = (dungeon_actor_ring_anchor)->unk_B0.address;
                if (is_selectable_menu_target(right)) {
                    status_page = resident_globals_page;
                    if ((*(ActorRecord **)(status_page + 0x14A8))->unk_B0.address != (*work->target)) {
                        new_timer = 8;
                        object = dungeon_actor_ring_anchor;
                        work->timer = new_timer;
                        work->target = (ActorRecord **)&object->unk_B0.address;
                        if (work->mode == 2) {
                            render->color.word = 0x00801010;
                        }
                    }
                }
            }
        }

        input = ((u32)controls->pressed_buttons);
        if (input & 0x20) {
            if (work->mode == 0) {
                (g_dungeon_status.activity_counts.parts.pending_action_count)--;
            }
            {
                u8 *flags_page;
                u16 work_flags;
                u16 *node_flags;
                node_flags = &NODE_HEADER(work)->flags;
                work_flags = *node_flags;
                flags_page = (u8 *)0x80080000;
                *node_flags = work_flags | NODE_REMOVE;
                *(u32 *)(flags_page + 0x14A0) |= 0x8000;
            }
            return;
        }
        if (input & 0x40) {
            work->state = 1;
            if (work->mode == 0) {
                if ((*work->target)->species == 0) {
                    s32 action;
                    s32 amount;
                    ActorRecord *object;
                    result = get_item_slot_number((s32)(unsigned long)work->selection_data);
                    action = 0x48;
                    result = (s32)((u32)result << 16);
                    amount = result >> 16;
                    object = dungeon_actor_ring_anchor;
                    append_packed_action_record(object, action, amount, 0);
                } else {
                    s32 amount;
                    ActorRecord *object;
                    result = get_item_slot_number((s32)(unsigned long)work->selection_data);
                    amount = (s16)result;
                    object = dungeon_actor_ring_anchor;
                    append_packed_action_record(object, 0x50,
                                  (*work->target) == object->unk_B0.address, amount);
                }
            }
        }
    } else {
        if (work->mode == 0) {
            ActorRecord **state_node;
            s32 count;
            ActorRecord *target_entity;
            ObjectPosition *target_pos;
            count = 8;
            state_node = work->target;
            counter_base_2 = D_800E0000;
            target_entity = (*state_node);
            target_pos = NODE_HEADER(target_entity)->position;
            select_nearby_target_and_initialize_slot(NODE_HEADER(target_entity), target_pos, count,
                          *(s16 *)(counter_base_2 - 0x319A));
            result = dispatch_dungeon_category_action((*work->target), work->selection_data, 0x15, 0);
            if ((s16)result < 0) {
                return;
            }
            (g_dungeon_status.activity_counts.parts.pending_action_count)--;
        }
        {
            u8 *flags_page;
            u16 work_flags;
            u16 *node_flags;
            node_flags = &NODE_HEADER(work)->flags;
            work_flags = *node_flags;
            flags_page = (u8 *)0x80080000;
            *node_flags = work_flags | NODE_REMOVE;
            *(u32 *)(flags_page + 0x14A0) |= 0x8000;
        }
        return;
    }

    work->counter++;
    if (work->mode == 2) {
        render->angle_z += 0x40;
    } else {
        trig_value = rsin((s16)work->counter << 7);
        work->vertical_offset += trig_value << 5;
    }
    if (work->mode == 0) {
        work->spin_phase &= 0x1F;
        if ((s16)work->spin_phase < 0x10) {
            render->angle_y += 0x80;
        }
        render->angle_y = ((render->angle_y + 0x400) & 0x7FF) - 0x400;
        work->spin_phase++;
    }
    if (render->frame_entry != 0) {
        advance_sprite_animation_and_textures(render);
    }
    trig_value = rcos(controls->view.camera_rotation.parts.viewAngle);
    out->x.w.i = (trig_value * work->radius >> 11) + work->target_x.w.i;
    trig_value = rsin(controls->view.camera_rotation.parts.viewAngle);
    out->y.w.i = (trig_value * work->radius >> 11) + work->target_y.w.i;
    out->z.v = work->vertical_offset + work->height.v + (work->height_bias << 15);
    return;
}

extern s32 has_enough_available_nodes(s32 limit);

extern u8 D_800DF368[];

typedef struct S_800BA074_1 {
    u8 pad_00[0x3D7C];
    u8 * unk_3D7C;
} S_800BA074_1;   /* page in create_item_target_selector */


/* Creates three linked display objects for the selection and initializes their appearance. */
void *create_item_target_selector(u8 *selection_data) {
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
            sprite->scale_y = 0x1000;
            sprite->scale_x = 0x1000;
            sprite->color.word = 0x2C808080;
            sprite->depth_bias = 4;

            if (part_index == 0) {
                select_nearby_target_and_initialize_slot(objects[0], transform, 8, camera_depth_target[0]);
                sprite->source = (void *)(unsigned long)lookup_item_category_mapped_value(selection_data[1], selection_data[0]);
            } else if (part_index == 1) {
                sprite->source = D_800DF368;
            } else {
                select_record_entry_and_value(sprite, menu_effect_sprite_entries, 0);
                sprite->flags |= 0xC;
            }
            {
                ObjectNodeHeader *object;
                ItemTargetMarkerBody *part_state;

                object = *object_slot;
                part_state = NODE_BODY(object);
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
                if (is_selectable_menu_target(((ActorRecord *)(global_page->unk_3D7C))->unk_AC.address) != 0) {
                    part_state->timer = 8;
                    part_state->target = (ActorRecord **)&((ActorRecord *)global_page->unk_3D7C)->unk_AC.address;
                    if (part_state->mode == last_part) {
                        sprite->color.word = 0x101080;
                    }
                } else if (is_selectable_menu_target(((ActorRecord *)(global_page->unk_3D7C))->unk_B0.address) != 0) {
                    part_state->timer = 8;
                    part_state->target = (ActorRecord **)&((ActorRecord *)global_page->unk_3D7C)->unk_B0.address;
                    if (part_state->mode == last_part) {
                        sprite->color.word = 0x801010;
                    }
                }
            }
        }

        part_index++;
        object_slot++;
    } while (part_index < 3);

    {
        g_dungeon_status.activity_counts.parts.pending_action_count += 1;
    }
    build_floating_number_widget(0, 0x27, 0x40, 0x209, 0, 0);
    build_owned_floating_number_widget(selection_data, 0x4C, 0x50, 0x200, 0, 2);
    return objects[0];
}

#ifndef NULL
#define NULL 0
#endif


/* Test flag 0x20000 for a valid object outside the excluded state. */
s32 is_selectable_menu_target(ActorRecord *object) {
    s32 code;
    if ((object == NULL) || ((object->species == 0x18) && (object->unk_B4.bytes[1] == 1))) {
        return 0;
    }
    if ((object->flags1C & 0x20000)) {
        return 1;
    }
    return 0;
}

extern void draw_projected_quad_with_depth_bias(void *unused, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);

/* Initialize scratchpad quad coordinates and process each linked node. */
s32 draw_linked_quad_chain(PulsingTileSpriteBody *node_payload, ObjectPosition *position, SpriteFrameState *sprite) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next;
    s32 result;

    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    scratch->vertices[2].vx = -31;
    scratch->vertices[0].vx = -31;
    scratch->vertices[3].vx = 31;
    scratch->vertices[1].vx = 31;
    scratch->vertices[1].vy = -31;
    scratch->vertices[0].vy = -31;
    scratch->vertices[3].vy = 31;
    scratch->vertices[2].vy = 31;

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
    result = 0;
    return result;
}

typedef struct S_800BA414_0 {
    u8 pad_00[0x20];
    u32 *ordering_table; /* the current draw context's depth buckets */
    u8 pad_24[0x9C];
    u32 unk_C0;
    u8 pad_C4[0x20];
    s32 unk_E4;
    s32 unk_E8;
    s32 unk_EC;
    u8 pad_F0[0x10];
    u32 unk_100;
    u16 unk_104;
} S_800BA414_0;   /* scratch in draw_projected_quad_with_depth_bias */

   /* state in draw_projected_quad_with_depth_bias */

typedef struct S_800BA414_3 {
    u8 pad_00[0x4];
    union { struct { s32 v; } at00; struct { u8 pad[0x3]; u8 v; } at03; } unk_04;   /* overlapping accesses */
    u16 unk_08;
    u16 unk_0A;
    u16 unk_0C;
    u16 unk_0E;
    u16 unk_10;
    u16 unk_12;
    u16 unk_14;
    u16 unk_16;
} S_800BA414_3;   /* prim in draw_projected_quad_with_depth_bias */

   /* *global in draw_projected_quad_with_depth_bias */

extern struct MATRIX *CompMatrix(void *, void *, void *);
void PushMatrix(void);
extern void PopMatrix(void);
extern void ReadRotMatrix(void *);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern u32 RotAverage4(void *, void *, void *, void *, void *, void *,
                         void *, void *, void *, void *);
extern struct MATRIX *RotMatrix(void *, void *);
extern void AddPrim(void *, void *, ...);
extern void SetPolyF4(void *);
extern void SetDrawMode(void *, s32, s32, s32, s32);

/* Project a quad and enqueue it with its draw mode when depth and screen bounds allow. */
void draw_projected_quad_with_depth_bias(void *unused, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    S_800BA414_0 *scratch;
    u8 *prim;
    GpuContext **state_slot;
    s16 depth_offset;
    u8 *rotation;
    u8 *local_matrix;
    u8 *view_matrix;
    u8 *combined_matrix;
    u8 *vertex_0;
    u8 *vertex_1;
    u8 *vertex_2;
    u8 *mode_ptr;
    s32 mode_zero;
    u8 *vertex_3;
    u8 *transform_flags;
    u8 *depth_cue;
    GpuContext *state;
    u8 *quad;
    u8 *draw_mode;
    u32 ot_index;
    u32 clip_test;
    s32 first_pair_visible;
    s32 first_three_visible;
    s32 third_visible;
    s32 corner_visible;

    (void)unused;
    state = g_game_work.draw_buffer;
    scratch = (S_800BA414_0 *)0x1F800000;
    depth_offset = depth_bias;
    scratch->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->unk_E4 = position->x.w.i;
    scratch->unk_E8 = position->y.w.i;
    scratch->unk_EC = position->z.w.i;
    prim = state->packetCursor;
    state_slot = &g_game_work.draw_buffer;

    PushMatrix();
    rotation = (u8 *)0x1F800100;
    local_matrix = (u8 *)0x1F8000D0;
    scratch->unk_100 = 0;
    scratch->unk_104 = 0;
    RotMatrix(rotation, local_matrix);
    view_matrix = (u8 *)0x1F80011C;
    ReadRotMatrix(view_matrix);
    view_matrix = (u8 *)0x1F80011C;
    local_matrix = (u8 *)0x1F8000D0;
    combined_matrix = (u8 *)0x1F800050;
    CompMatrix(view_matrix, local_matrix, combined_matrix);
    combined_matrix = (u8 *)0x1F800050;
    SetTransMatrix(combined_matrix);
    combined_matrix = (u8 *)0x1F800050;
    SetRotMatrix(combined_matrix);

    depth_cue = (u8 *)0x1F800090;
    transform_flags = (u8 *)0x1F800094;
    vertex_0 = (u8 *)0x1F800070;
    vertex_1 = (u8 *)0x1F800078;
    vertex_2 = (u8 *)0x1F800080;
    vertex_3 = (u8 *)0x1F800088;
    ot_index = (RotAverage4(vertex_0, vertex_1, vertex_2, vertex_3,
                              prim + 8, prim + 0xC, prim + 0x10, prim + 0x14,
                              depth_cue, transform_flags) -
                depth_offset) - 8;
    scratch->unk_C0 = ot_index;

    if (ot_index < 0x1E0U) {
        first_pair_visible = 0;
        clip_test = ((S_800BA414_3 *)prim)->unk_08;
        clip_test = (u16)(clip_test + 0x20);
        if (clip_test < 0x181U) {
            clip_test = ((S_800BA414_3 *)prim)->unk_0A;
            clip_test = (u16)(clip_test + 0x20);
            first_pair_visible = clip_test < 0x121U;
        }
        corner_visible = 0;
        clip_test = ((S_800BA414_3 *)prim)->unk_0C;
        clip_test = (u16)(clip_test + 0x20);
        if (clip_test < 0x181U) {
            clip_test = ((S_800BA414_3 *)prim)->unk_0E;
            clip_test = (u16)(clip_test + 0x20);
            corner_visible = clip_test < 0x121U;
        }
        first_three_visible = 0;
        first_pair_visible |= corner_visible;
        clip_test = ((S_800BA414_3 *)prim)->unk_10;
        clip_test = (u16)(clip_test + 0x20);
        if (clip_test < 0x181U) {
            clip_test = ((S_800BA414_3 *)prim)->unk_12;
            clip_test = (u16)(clip_test + 0x20);
            first_three_visible = clip_test < 0x121U;
        }
        corner_visible = 0;
        third_visible = first_three_visible;
        first_three_visible = first_pair_visible | third_visible;
        clip_test = ((S_800BA414_3 *)prim)->unk_14;
        clip_test = (u16)(clip_test + 0x20);
        if (clip_test < 0x181U) {
            clip_test = ((S_800BA414_3 *)prim)->unk_16;
            clip_test = (u16)(clip_test + 0x20);
            corner_visible = clip_test < 0x121U;
        }
        clip_test = first_three_visible | corner_visible;

        if (clip_test != 0) {
            ((S_800BA414_3 *)prim)->unk_04.at00.v = sprite->color.word;
            SetPolyF4(prim);
            quad = prim;
            draw_mode = prim + 0x18;
            ((S_800BA414_3 *)prim)->unk_04.at03.v |= 2;
            prim += 0x24;
            AddPrim(scratch->ordering_table + scratch->unk_C0, quad);
            mode_ptr = draw_mode;
            mode_zero = 0;
            SetDrawMode(mode_ptr, (s32)mode_zero, (s32)mode_zero, 0x20, 0);
            AddPrim(scratch->ordering_table + scratch->unk_C0, draw_mode);
        }
    }

    (*state_slot)->packetCursor = prim;
    PopMatrix();
}

extern s32 rsin(s32, ...);
extern u16 D_800DF37C;

/* Updates enabled output channels with a shared value and sets flags when active. */
void update_pulsing_sprite_color(PulsingTileSpriteBody *channel_config, ObjectPosition *unused, SpriteFrameState *output) {
    s8 channel_value;

    if (D_800DF37C != 0) {
        NODE_HEADER(channel_config)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    channel_value = (rsin(g_game_work.frame_counter << 8) >> 7) - 0x80;
    if (channel_config->channels.c.r != 0) {
        output->color.c.r = channel_value;
    }
    if (channel_config->channels.c.g != 0) {
        output->color.c.g = channel_value;
    }
    if (channel_config->channels.c.b != 0) {
        output->color.c.b = channel_value;
    }
}

/* Externals (never defined here -- the overlay gate's linker resolves them). */
extern s32 draw_linked_quad_chain(PulsingTileSpriteBody *node_payload, ObjectPosition *position, SpriteFrameState *sprite);

/* Creates an object at the tile center with the supplied Z coordinate and user data. */
void *create_pulsing_tile_sprite(u16 tile_x, u16 tile_y, s16 coord_z, s32 user_data) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    u32 tile_x_u32;
    u32 tile_y_u32;

    object = allocate_flagged_object_node(0x202);
    if (object != 0) {
        PulsingTileSpriteBody *body;

        object->update_callback = update_pulsing_sprite_color;
        register_node(object, draw_linked_quad_chain);
        position = object->position;
        tile_x_u32 = (u32)tile_x & 0xFFFFU;
        position->x.w.i = (tile_x_u32 * 64) + 0x20;
        tile_y_u32 = (u32)tile_y & 0xFFFFU;
        position->y.w.i = (tile_y_u32 * 64) + 0x20;
        position->z.w.i = coord_z;
        body = NODE_BODY(object);
        body->channels.word = user_data;
    }
    return object;
}
#include "shared/def_table.h"
#include "shared/dir_step.h"

/* cfail-repair: tf7-phase1-cache-v3 */
void flag_nodes_with_callback_for_removal(s32 *); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */                  /* extern */
typedef struct S_8006DE24_Entry {
    u8 pad[0x12];
    u8 type;
    u8 pad13;
} S_8006DE24_Entry;
extern void * create_pulsing_tile_sprite(u16 tile_x, u16 tile_y, s16 coord_z, s32 user_data);
extern ActorRecord *menu_effect_cached_actor;
extern u16 D_800DF378;
extern u16 D_800DF37A;
extern u8 D_800DF380[];

/* Updates marked dungeon tiles for the selected entity, mode, and facing. */
void update_selection_tile_markers(ActorRecord *entity, s32 selection) {
    s16 surface_height;
    s32 height;
    s16 forward_height;
    s16 adjacent_height;
    s16 range_height;
    s32 *tile_list;
    register s32 direction;
    s32 mode;
    s32 entry_value;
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
    if (menu_effect_cached_actor != entity || D_800DF37A != entity->facing || D_800DF378 != (selection & 0xFFFF)) {
        angle = entity->facing;
        menu_effect_cached_actor = entity;
        D_800DF378 = selection;
        D_800DF37A = angle;
        flag_nodes_with_callback_for_removal(update_pulsing_sprite_color);
        direction = (entity->facing >> 9) & 7;
        mode = selection & 0x3FFF;
        position = NODE_HEADER(entity)->position;
        height = entity->ground_height;
        tile_x = position->x.unsigned_parts.integer >> 6;
        tile_z = position->y.unsigned_parts.integer >> 6;
        mode_index = mode;
        if (mode_index == 8) {
            forward_steps = 1;
            if ((entity->species == 0x16) && (entity->carried_item.unk_00 == 0xF)) {
                forward_steps = 0xA;
            }
            if (forward_steps > 0) {
                do {
                    forward_height = height - 0x20;
                    tile_x += dir_step_x[direction];
                    tile_z += dir_step_y[direction];
                    surface_height = sample_terrain_surface_height(((tile_x << 6) + 0x20) & 0xFFE0, ((tile_z << 6) + 0x20) & 0xFFE0,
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
            adjacent_steps = 1;
            do {
                adjacent_height = height - 0x20;
                tile_x += dir_step_x[direction];
                tile_z += dir_step_y[direction];
                surface_height = sample_terrain_surface_height(((tile_x << 6) + 0x20) & 0xFFE0, ((tile_z << 6) + 0x20) & 0xFFE0,
                    adjacent_height);
                height = surface_height;
                if (height >= 0x201) {
                    break;
                }
                create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_z & 0xFFFF, height, 0xFF00);
                adjacent_steps -= 1;
            } while (adjacent_steps > 0);
            return;
        }
        if (mode_index == 12) {
            create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_z & 0xFFFF, height, 0xFFFF);
            return;
        }
        if ((u32) (mode - 1) >= 3U) {
            return;
        }
        entry_value = (mode_index - 1) * 3;
        entry_id = *((u8 *) entity + entry_value + 8);
        entry_type = item_action_definitions[entry_id].kind;
        if (entry_type == 1) {
            forward_steps = D_800DF380[entry_id] & 0x1F;
            if (forward_steps > 0) {
                do {
                    range_height = height - 0x20;
                    tile_x += dir_step_x[direction];
                    tile_z += dir_step_y[direction];
                    surface_height = sample_terrain_surface_height(((tile_x << 6) + 0x20) & 0xFFE0, ((tile_z << 6) + 0x20) & 0xFFE0,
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
                create_pulsing_tile_sprite(child_position->x.unsigned_parts.integer >> 6, child_position->y.unsigned_parts.integer >> 6,
                    child->ground_height, 0xFF);
            }
        }
    }
}
/* Warning: struct S_8006DE24_Entry is not defined (only forward-declared) */

typedef struct DungeonObject DungeonObject;
struct DungeonObject {
    void *state;
    u8 pad04[0x0A];
    s16 coord;
    u8 active;
    u8 count;
    s8 level;
};

typedef struct Scratch_800B5448 Scratch_800B5448;

typedef struct S_800BABA8_0_pre {
    s8 unk_00;
    u8 pad_01[0x3];
} S_800BABA8_0_pre;   /* the 0x4 bytes before dst in draw_particle_effect_primitives, addressed as dst[-1] */

typedef struct S_800BABA8_0 {
    s8 unk_00;
    u8 pad_01[0xC];
    s8 unk_0D;
    s8 unk_0E;
    s8 unk_0F;
    u8 pad_10[0x5];
    s8 unk_15;
    s8 unk_16;
    s8 unk_17;
} S_800BABA8_0;   /* dst in draw_particle_effect_primitives */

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
extern s32 RotTransPers(void *, void *, ...);
extern void AddPrim(void *, void *, ...);
extern void SetDrawMode(void *, s32, s32, s32, s32);
extern s16 func_80069EF8(void);

/* Advances particle levels and emits colored effect primitives into the dungeon display list. */
s32 draw_particle_effect_primitives(DungeonObject *object, u16 *position) {
    GpuContext *root = g_game_work.draw_buffer;
    GameWork *root_slot = &g_game_work;
    u8 *packet_cursor = root->packetCursor;
    Scratch_800B5448 *scratch;
    s16 particle = 0;
    u8 *scratch_90 = (u8 *)0x1F800090;
    u8 *scratch_94;
    void *packet;

    object->count = 0;
    scratch = (Scratch_800B5448 *)0x1F800000;
    scratch->ordering_table = &root_slot->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->values[0] = position[1];
    scratch->values[1] = position[3];
    scratch_94 = (u8 *)0x1F800094;
    scratch->values[2] = position[5];
    do {
        {
            DungeonObject *level_entry = (DungeonObject *)((u8 *)object + (s16)particle);
            level_entry->level += 4;
            if ((s8)level_entry->level >= 48) {
                if (object->active != 0) {
                    level_entry->level = 48;
                    continue;
                }
                level_entry->level = 0;
            }
        }
        {
            s32 particle_index = particle;
            (*(s32 *)((u8 *)((void *)(packet_cursor + 7)) + -3)) = 0;
            (*(s32 *)((u8 *)((void *)(packet_cursor + 7)) + 5)) = 0;
            scratch->x70 = scratch->values[0] +
                ((rcos((particle_index + (object->coord << 6)) << 7) << 4) >> 11);
            scratch->x78 = scratch->x70;
            scratch->y72 = scratch->values[1] +
                ((rsin((particle_index + (object->coord << 6)) << 7) << 4) >> 11);
            scratch->y7A = scratch->y72;
            scratch->z74 = scratch->values[2] -
                *(s8 *)((u8 *)object + particle_index + 0x12) * 2;
            scratch->z7C = scratch->z74 + 64;

            {
                s16 intensity = func_80069EF8();
                s8 particle_level = *(s8 *)((u8 *)object + particle_index + 0x12);
                if (particle_level >= 33) {
                    intensity = intensity / (particle_level - 32);
                } else if (particle_level < 16) {
                    intensity = intensity / (16 - particle_level);
                }
                ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_0D = (*(s32 *)((u8 *)object->state + 0x14) & 1)
                    ? intensity : 0;
                ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_15 =
                    ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_0D;
                ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_0E = (*(s32 *)((u8 *)object->state + 0x14) & 4)
                    ? intensity : 0;
                ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_16 =
                    ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_0E;
                ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_0F = (*(s32 *)((u8 *)object->state + 0x14) & 2)
                    ? intensity : 0;
                ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_17 =
                    ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_0F;
            }

            scratch->length = RotTransPers(&scratch->x70, (void *)(packet_cursor + 8),
                scratch_90, scratch_94);
            (*(s32 *)((u8 *)((void *)(packet_cursor + 7)) + 9)) = (*(s32 *)((u8 *)((void *)(packet_cursor + 7)) + 1));
            (*(u16 *)((u8 *)((void *)(packet_cursor + 7)) + 9)) += 4;
            scratch->length += RotTransPers(&scratch->x78, (void *)(packet_cursor + 24),
                scratch_90, scratch_94);
            (*(s32 *)((u8 *)((void *)(packet_cursor + 7)) + 25)) = (*(s32 *)((u8 *)((void *)(packet_cursor + 7)) + 17));
            (*(u16 *)((u8 *)((void *)(packet_cursor + 7)) + 25)) += 2;
            scratch->length >>= 1;
            ((S_800BABA8_0_pre *)((void *)(packet_cursor + 7)))[-1].unk_00 = 8;
            ((S_800BABA8_0 *)((void *)(packet_cursor + 7)))->unk_00 = 58;
            packet = ((s8 *)((void *)((s8 *)((void *)(packet_cursor + 7)) + 36)) + 12);
            AddPrim(&scratch->ordering_table[scratch->length],
                (void *)packet_cursor);
            packet_cursor += 36;
            SetDrawMode((void *)packet_cursor, 0, 0, 96, 0);
            AddPrim(&scratch->ordering_table[scratch->length],
                (void *)packet_cursor);
            {
                u8 drawn_count = object->count;
                packet_cursor += 12;
                object->count = drawn_count + 1;
            }
        }
    } while ((particle = particle + 1) < 32);
    root_slot->draw_buffer->packetCursor = packet_cursor;
    {
        s32 result = 0;
        return result;
    }
}
#include "dungeon/effect/screen/actor_linked_particle.h"

struct DungeonObject;
extern s32 draw_particle_effect_primitives(struct DungeonObject *object, u16 *position);


/* Initializes random values, advances counters, and flags the object when inactive. */
void update_actor_linked_particle_effect(ActorLinkedParticleEffectBody *object) {
    s16 next_index;
    s16 state;
    s16 sample_index;
    u16 cycle_tick;
    u8 ramp_step;

    state = object->unk_0A;
    if (state != 0) {
        if (state != 1) {
            return;
        }
    } else {
        sample_index = 0;
        do {
            object->particle_values[sample_index] = (s8) (rand() & 0x1F);
            next_index = sample_index + 1;
            sample_index = next_index;
        } while (next_index < 0x40);
        object->unk_0E = 0U;
        object->unk_10 = 0;
        object->particle_values[0x20] = 0U;
        object->unk_11 = 1U;
        register_node(NODE_HEADER(object), draw_particle_effect_primitives);
        object->unk_0A = (s16) ((u16) object->unk_0A + 1);
    }
    cycle_tick = object->unk_0E + 1;
    object->unk_0E = cycle_tick;
    if ((s16) cycle_tick >= 0x11) {
        object->unk_0E = 0U;
    }
    ramp_step = object->particle_values[0x20] + 1;
    object->particle_values[0x20] = ramp_step;
    if ((s8) ramp_step >= 0x21) {
        object->particle_values[0x20] = 0x20U;
        object->unk_10 = 1;
    }
    if (object->unk_11 == 0) {
        NODE_HEADER(object)->flags = (u16) (NODE_HEADER(object)->flags | 0x8000);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

typedef struct S_800BB044_0 {
    u8 pad_00[0x8];
    s32 unk_08;
    u8 pad_0C[0x4];
    void (*unk_10)(void *);
    u8 pad_14[0xC];
    void * unk_20;
    u8 pad_24[0x8];
    u16 unk_2C;
} S_800BB044_0;

typedef struct S_800BB044_1 {
    s32 unk_00;
    u8 pad_04[0x3E];
    u16 unk_42;
} S_800BB044_1;   /* arg0 in create_actor_linked_effect; pointer addresses record offset 0x18 */

extern void update_actor_linked_particle_effect(ActorLinkedParticleEffectBody *object);

/* Creates an object linked to the source data and copies its record fields. */
void create_actor_linked_effect(ActorRecord *source_data) {
    S_800BB044_0 *created_object;

    created_object = allocate_list_node(0x202, &NODE_HEADER(source_data)->next);
    if (created_object != 0) {
        created_object->unk_10 = update_actor_linked_particle_effect;
        created_object->unk_20 = source_data;
        created_object->unk_08 = (s32) ((S_800BB044_1 *)((u8 *)source_data - 0x18))->unk_00;
        created_object->unk_2C = (u16) ((S_800BB044_1 *)((u8 *)source_data - 0x18))->unk_42;
        play_sound_if_enabled(0x703);
    }
}

typedef struct {
    u8 pad00[0x10];
    s16 tile_x;
    s16 tile_y;
    u8 pad14[6];
    u16 unk1A;
    s16 tile_flag_mode;
    u16 ticks_left;
    s16 slot_index;
} Func800B5948Object;

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"


/* Updates the object's countdown and triggers an effect when it expires. */
void update_timed_tile_effect(Func800B5948Object *object, ObjectPosition *unused, SpriteFrameState *related_object) {
    u16 ticks_left;

    if (g_dungeon_status.flags & 0x10) {
        ticks_left = object->ticks_left - 1;
        object->ticks_left = ticks_left;
        if ((ticks_left << 0x10) <= 0) {
            if (object->tile_flag_mode == 1) {
                update_map_cell_flags_with_item_limit(object->tile_x, object->tile_y, 2);
            } else {
                update_map_cell_flags_with_item_limit(object->tile_x, object->tile_y, 0x10);
            }
            clear_slot_and_detach_entity(object->slot_index);
            return;
        }
    }
    related_object->angle_z = related_object->angle_z + 0x40;
}
typedef struct
{
    void *next;
    u8 pad04[0x0D - 4];
    u8 field0D;
    u8 pad0E[0x14 - 0x0E];
    s16 state;
    s16 count;
    u16 flags;
    s16 phase;
}
S_800BB14C;
/* Animates the target amount and selected channels, then marks the effect finished after fading. */
void update_pulsing_color_fade(void *effect_data, register S_800BB14C *effect, SpriteFrameState *target)
{
    s16 state;
    effect = effect_data;
    state = effect->state;
    switch (state) {
    case 0:
    {
        s16 phase = effect->phase;
        u16 amount = target->scale_y + (phase * 0x10);
        target->scale_y = amount;
        if (amount < 0x4001U) {
            target->scale_y = 0x4000;
            effect->state = ((s16) effect->state) + 1;
        }
    }
    case 1:
        if ((((SpriteFrameState *) effect->next)->scale_y & 0x8000) != 0) {
            effect->count = 4;
            effect->state = 2;
        }
        break;
    case 2:
    {
        s16 fade_ticks = effect->count;
        if (fade_ticks != 0) {
            u16 amount = target->scale_y;
            target->scale_y = amount - (((s32) amount) / fade_ticks);
        }
    }
        {
            s16 fade_ticks = ((u16) effect->count) - 1;
            effect->count = fade_ticks;
            if (fade_ticks < 0) {
                u16 header_flags = ((u16 *) effect)[-1];
                ((u16 *) effect)[-1] = header_flags | NODE_REMOVE;
                object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
                return;
            }
        }
        break;
    }
    {
        u16 phase;
        s8 pulse_value;
        u8 pulse_step;
        phase = effect->phase;
        phase += 1;
        pulse_value = (effect->field0D - 4) & 0xBF;
        /* BYTES: reorg mostly_true_jump: LOOP_BEG before the join label decides a delay-slot fill (ledger/onetrip_loadbearing.jsonl: dungeon/func_800B59EC). */
        do {
            effect->phase = phase;
        }
        while (0);
        effect->field0D = pulse_value;
        pulse_step = effect->phase;
        pulse_step &= 0x1F;
        if ((phase & 0x20) != 0) {
            pulse_value = 0x30 - pulse_step;
        }
        else {
            pulse_value = pulse_step + 0x10;
        }
        if (effect->flags & 1) {
            target->color.c.r = pulse_value;
        }
        if (effect->flags & 2) {
            target->color.c.g = pulse_value;
        }
        if (effect->flags & 4) {
            target->color.c.b = pulse_value;
        }
    }

    return;
}

   /* state in draw_sprite_or_fill_rect */

typedef struct S_800BB2E4_1 {
    u16 unk_00;
    s16 unk_02;
    u16 unk_04;
    u16 unk_06;
} S_800BB2E4_1;   /* arg2_r in draw_sprite_or_fill_rect */

typedef struct S_800BB2E4_2 {
    u8 pad_00[0x3];
    s8 unk_03;
    union { struct { s32 v; } at00; struct { u8 pad[0x3]; s8 v; } at03; } unk_04;   /* overlapping accesses */
    union {
        struct { s32 v; } at00;
        struct { u16 v; } at00u;
        struct { u8 pad[0x2]; u16 v; } at02;
        struct { u8 pad[0x2]; s16 v; } at02u;
    } unk_08;   /* overlapping accesses */
    union {
        struct { s32 v; } at00;
        struct { u16 v; } at00u;
        struct { u8 pad[0x2]; u16 v; } at02;
    } unk_0C;   /* overlapping accesses */
} S_800BB2E4_2;   /* packet in draw_sprite_or_fill_rect */

typedef struct {
    s16 x;
    s16 y;
} CoordPair;

extern void AddPrim(void *, void *, ...);
extern void SetDrawArea(void *, void *);
extern void SetPriority(void *, s32, s32);
struct Position;
struct Position;

/* Queues a line or filled rectangle with optional content and drawing state commands. */
void draw_sprite_or_fill_rect(s32 *line_start, s32 *line_end, u8 *rect, s16 fill, void *content_id)
{
    CoordPair bottom_center;
    GpuContext **state_addr;
    GpuContext *state;
    GpuContext *buf;
    u32 *ordering_table;
    S_800BB2E4_2 *packet;
    u8 *primitive;
    s32 y;
    s16 odd;

    state_addr = &g_game_work.draw_buffer;
    state = g_game_work.draw_buffer;
    ordering_table = &state->orderTag[528];
    odd = state != upper_draw_context;

    if (content_id != 0) {
        primitive = state->packetCursor;
        state->packetCursor = primitive + 0xC;
        SetPriority(primitive, 0, 0);
        AddPrim(ordering_table, primitive);

        bottom_center.x = ((S_800BB2E4_1 *)rect)->unk_00 + (s16)((S_800BB2E4_1 *)rect)->unk_04 / 2;
        bottom_center.y = ((S_800BB2E4_1 *)rect)->unk_02 + ((S_800BB2E4_1 *)rect)->unk_06;
        draw_transformed_sprite_with_clip_rect(content_id, rect, &bottom_center, 0, 0);
        buf = g_game_work.draw_buffer;
        primitive = buf->packetCursor;
        buf->packetCursor = primitive + 0xC;
        SetPriority(primitive, 1, 0);
        AddPrim(ordering_table, primitive);
    } else if (fill == 0) {
        packet = state->packetCursor;
        state->packetCursor = (u8 *)packet + 0x10;
        packet->unk_08.at00.v = *line_start;
        packet->unk_0C.at00.v = *line_end;
        if (odd) {
            packet->unk_08.at02.v -= 0xE0;
            packet->unk_0C.at02.v -= 0xE0;
        }
        packet->unk_03 = 3;
        packet->unk_04.at00.v = 0;
        packet->unk_04.at03.v = 0x40;
        AddPrim(ordering_table, packet);

        buf = g_game_work.draw_buffer;
        primitive = buf->packetCursor;
        buf->packetCursor = primitive + 0xC;
        SetPriority(primitive, 0, 0);
        AddPrim(ordering_table, primitive);
    }

    if (fill != 0) {
        buf = *state_addr;
        packet = buf->packetCursor;
        buf->packetCursor = (u8 *)packet + 0x10;
        packet->unk_04.at00.v = 0x60000000;
        packet->unk_03 = 3;
        packet->unk_08.at00u.v = ((S_800BB2E4_1 *)rect)->unk_00;
        y = ((S_800BB2E4_1 *)rect)->unk_02;
        if (odd) {
            y -= 0xE0;
        }
        packet->unk_08.at02u.v = y;
        packet->unk_0C.at00u.v = ((S_800BB2E4_1 *)rect)->unk_04;
        packet->unk_0C.at02.v = ((S_800BB2E4_1 *)rect)->unk_06;
        AddPrim(ordering_table, packet);

        buf = *state_addr;
        primitive = buf->packetCursor;
        buf->packetCursor = primitive + 0xC;
        SetPriority(primitive, 0, 1);
        AddPrim(ordering_table, primitive);

        buf = *state_addr;
        primitive = buf->packetCursor;
        buf->packetCursor = primitive + 0xC;
        SetDrawArea(primitive, rect);
        AddPrim(ordering_table, primitive);
    }
}

extern s32 rsin(s32, ...);
extern s32 rcos(s32, ...);


   /* arg1 in update_five_point_effect */


   /* global_ptr in update_five_point_effect */

/* Draws a growing five-point pattern and updates its rotating fade-out effect. */
void update_five_point_effect(FivePointEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 draw_params[2];
    s16 start_xy[2];
    s16 end_xy[2];
    s16 end_y;
    s16 line_angle;
    s16 arc_length;
    s32 arc_angle;
    s32 base_angle;
    s32 start_angle = -0x400;
    s32 radius_decay;
    register s32 packet_or_angle;
    SpriteFrameState *packet_or_angle_2;
    SpriteFrameState *saved_sprite;
    s32 segment_index;
    s32 point_index;
    u16 rotation;
    u16 phase_ticks;
    u16 next_phase;
    u16 fade_ticks;
    u8 red;
    u8 green;
    u8 blue;
    SpriteColor *color;

    draw_params[0] = 0x01000340;
    draw_params[1] = 0x460044;
    packet_or_angle_2 = (SpriteFrameState *)&effect->pad_00[0xC];
    advance_sprite_animation_and_textures(packet_or_angle_2);
    saved_sprite = sprite;
    NODE_HEADER(effect)->sprite = packet_or_angle_2;
    draw_sprite_or_fill_rect(NULL, NULL, draw_params, 0, effect);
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
        draw_sprite_or_fill_rect(start_xy, end_xy, draw_params, 0, NULL);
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
            draw_sprite_or_fill_rect(start_xy, end_xy, draw_params, 0, NULL);
            start_xy[0] = (u16) end_xy[0];
            start_xy[1] = (u16) end_xy[1];
        }
        arc_length = (u16) effect->point_radii[point_index] + 1;
        effect->point_radii[point_index] = arc_length;
        base_angle += 0x333;
        if (arc_length >= 0x1F) {
            effect->point_radii[point_index] = 0x1F;
            if (effect->phase == 0) {
                if (effect->unk_60() != 0) {
                    effect->particle_height = 0x120;
                    effect->phase++;
                    play_sound_if_enabled(0x603);
                }
            }
            effect->unk_4C = 0x20;
        }
    }
    draw_sprite_or_fill_rect(NULL, NULL, draw_params, 1, NULL);
    NODE_HEADER(effect)->sprite = saved_sprite;
    if (effect->phase != 0) {
        effect->orbit_angle = (u16) (effect->orbit_angle + 0x100);
        point_index = 0;
        do {
            point_index = point_index + 1;
            rotation = effect->orbit_angle + 0x400;
            effect->orbit_angle = rotation;
            create_orbiting_color_particle(position->x.w.i, position->y.w.i, position->z.w.i, (s16) rotation,
                (s32) effect->particle_height, (s32) effect->orbit_speed,
                effect->particle_color.word, 6);
        } while (point_index < 4);
        if (effect->orbit_speed < 0x20) {
            effect->orbit_speed = (s16) ((u16) effect->orbit_speed + 1);
        }
        if (effect->phase == 1) {
            phase_ticks = effect->phase_timer + 1;
            effect->phase_timer = phase_ticks;
            if ((s16) phase_ticks >= 0x21) {
                next_phase = effect->phase + 1;
                effect->phase_timer = 0x10U;
                effect->phase = next_phase;
                return;
            }
        } else {
            red = effect->particle_color.c.r;
            color = &effect->particle_color;
            color->c.r = (u8) (red - ((s32) red / (s16) effect->phase_timer));
            green = color->c.g;
            color->c.g = (u8) (green - ((s32) green / (s16) effect->phase_timer));
            blue = color->c.b;
            color->c.b = (u8) (blue - ((s32) blue / (s16) effect->phase_timer));
            radius_decay = (s16) effect->particle_height / (s16) effect->phase_timer;
            effect->particle_height = (s16) ((u16) effect->particle_height - radius_decay);
            fade_ticks = effect->phase_timer - 1;
            effect->phase_timer = fade_ticks;
            if ((fade_ticks << 0x10) <= 0) {
                g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (((u16)g_dungeon_status.activity_counts.parts.pending_action_count) - 1);
                NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | OBJECT_REMOVE_PENDING);
                object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            }
        }
    }
}

/* cfail-repair: tf7-phase1-cache-v3 */

/* Render the linked menu nodes starting at this body, position and sprite. */
s32 draw_linked_menu_sprites(u8 *buffer, ObjectPosition *position, SpriteFrameState *data) {
    draw_linked_sprites_clipped(buffer, position, data);
    return 0;
}

extern void update_five_point_effect(FivePointEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
extern s32 draw_linked_menu_sprites(u8 *buffer, ObjectPosition *position, SpriteFrameState *data);

/* Creates an effect at the tile center and initializes its rendering and five angles. */
void *create_five_point_effect(s16 tile_x, s16 tile_y, s16 pos_z, void *transform_data, s16 scale, s32 setup_word_5c,
    s32 setup_word_60) {
    s32 call_data[2];
    s16 angle;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteFrameState *render_data;
    s16 held_pos_z = pos_z;
    void *held_transform = transform_data;
    FivePointEffectBody *setup_base;

    call_data[0] = 0x01000340;
    call_data[1] = 0x01000080;
    draw_sprite_or_fill_rect(0, 0, call_data, 1, 0);
    effect = allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (effect != NULL) {
        s32 angle_index;
        FivePointEffectBody *setup_cursor;

        play_sound_if_enabled(0x704);
        effect->update_callback = update_five_point_effect;
        register_node(effect, draw_linked_menu_sprites);
        position = effect->position;
        position->x.w.i = (s16) (((s32) (tile_x << 0x10) >> 0xA) + 0x20);
        position->y.w.i = (s16) (((s32) (tile_y << 0x10) >> 0xA) + 0x20);
        position->z.w.i = held_pos_z;
        render_data = effect->sprite;
        render_data->source = &familiar_restore_sprite_data;
        render_data->scale_y = 0x1000;
        render_data->scale_x = 0x1000;
        render_data->color.word = 0x808080;
        render_data->depth_bias = 8;
        setup_base = NODE_BODY(effect);
        select_record_entry_and_value((u8 *)effect + 0x2C, held_transform, 0);
        setup_cursor = setup_base;
        setup_cursor->scale_y = (s16) scale;
        setup_cursor->scale_x = (s16) scale;
        setup_cursor->initial_color = 0x808080;
        angle = -0x400;
        setup_cursor->particle_color.word = setup_word_5c;
        angle_index = 0;
        setup_cursor->unk_60 = (s32 (*)())(unsigned long)setup_word_60;
        do {
            setup_cursor->point_angles[angle_index] = angle;
            angle += 0x999;
            angle_index += 1;
        } while (angle_index < 5);
        select_nearby_target_and_initialize_slot((&scene_object_list_anchor.next), &view_reference_entity.x.v, 8, 0x300);
    }
    return effect;
}




extern s32 rsin(s32, ...);
extern s32 rcos(s32, ...);

/* Updates angular motion and fades three channels in, holds them, then fades them out. */
void update_orbiting_color_particle(OrbitingColorParticleBody *state, ObjectPosition *output, SpriteFrameState *interp) {
    output->x.w.i = state->center_x + (rcos(state->angle) >> state->shift);
    output->y.w.i = state->center_y + (rsin(state->angle) >> state->shift);
    state->angle = state->angle + state->angle_step;
    interp->angle_z = state->angle + 0x400;

    if (state->mode == 0) {
        interp->color.c.r = interp->color.c.r + (state->target_color.c.r - interp->color.c.r) / state->count;
        interp->color.c.g = interp->color.c.g + (state->target_color.c.g - interp->color.c.g) / state->count;
        interp->color.c.b = interp->color.c.b + (state->target_color.c.b - interp->color.c.b) / state->count;
        state->count = state->count - 1;
        if (state->count <= 0) {
            state->count = 8;
            state->mode = state->mode + 1;
        }
    } else if (state->mode == 1) {
        state->count = state->count - 1;
        if (state->count <= 0) {
            state->count = 4;
            state->mode = state->mode + 1;
        }
    } else {
        interp->color.c.r = interp->color.c.r - interp->color.c.r / state->count;
        interp->color.c.g = interp->color.c.g - interp->color.c.g / state->count;
        interp->color.c.b = interp->color.c.b - interp->color.c.b / state->count;
        state->count = state->count - 1;
        if (state->count <= 0) {
            NODE_HEADER(state)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}

#include "sdk/libgte_matrix.h"


   /* arg1 in draw_shaded_vertical_quad */

   /* *global in draw_shaded_vertical_quad */

   /* arg2 in draw_shaded_vertical_quad */


extern struct MATRIX *CompMatrix(void *, void *, void *);
void PushMatrix(void);
extern void PopMatrix(void);
extern void ReadRotMatrix(void *);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern u32 RotAverage4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *);
extern struct MATRIX *RotMatrix(void *, void *);
extern void AddPrim(void *, void *, ...);
extern void SetPolyG4(void *);
extern void SetDrawMode(void *, s32, s32, s32, s32);

/* Projects and queues a shaded quad with optional semitransparency. */
void draw_shaded_vertical_quad(OrbitingColorParticleBody *object, ObjectPosition *position, SpriteFrameState *appearance, s32 unused_draw_value)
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

    scratch->angles.vx = appearance->angle_x;
    scratch->angles.vz = appearance->angle_z;
    scratch->angles.vy = appearance->angle_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    ReadRotMatrix(&scratch->view_matrix);
    CompMatrix(&scratch->view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);

    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    end_z = -object->vertical_extent;
    scratch->vertices[3].vx = 0x10;
    scratch->vertices[1].vx = 0x10;
    scratch->vertices[2].vx = 0;
    scratch->vertices[0].vx = 0;
    scratch->vertices[1].vy = 0;
    scratch->vertices[0].vy = 0;
    scratch->vertices[3].vy = 0;
    scratch->vertices[2].vy = 0;
    scratch->vertices[3].vz = end_z;
    scratch->vertices[2].vz = end_z;

    /* The GTE writes each adjacent coordinate pair as a word. */
    depth_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                          &scratch->vertices[2], &scratch->vertices[3],
                          (s32 *)&prim->x0, (s32 *)&prim->x1,
                          (s32 *)&prim->x2, (s32 *)&prim->x3,
                          &scratch->depth_cue, &scratch->gte_flag);
    scratch->sort_depth = depth_index;

    if (depth_index < 0x1E0U) {
        color_word = appearance->color.word;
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

        if (appearance->flags & 4) {
            prim->code |= 2;
        }

        AddPrim(scratch->ordering_table + scratch->sort_depth, prim);
        prim++;

        if (appearance->flags & 4) {
            DR_MODE *mode = (DR_MODE *)prim;
            SetDrawMode(mode, 0, 0, 0x20, 0);
            AddPrim(scratch->ordering_table + scratch->sort_depth, mode);
            prim = (POLY_G4 *)(mode + 1);
        }
    }

    PopMatrix();
    (*render_ctx)->packetCursor = prim;
}

extern void draw_shaded_vertical_quad(struct OrbitingColorParticleBody *object, ObjectPosition *position, SpriteFrameState *appearance, s32 unused_draw_value);

/* Process each linked state using the signed halfword at data offset 6. */
s32 draw_shaded_quad_chain(OrbitingColorParticleBody *initial_state, ObjectPosition *context, SpriteFrameState *data) {
    OrbitingColorParticleBody *state = initial_state;
    ObjectNodeHeader *next_node;

    for (;;) {
        draw_shaded_vertical_quad(state, context, data, data->depth_bias);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            return 0;
        }
        state = NODE_BODY(next_node);
        context = next_node->position;
        data = next_node->sprite;
    }
}

extern void update_orbiting_color_particle(struct OrbitingColorParticleBody *state, ObjectPosition *output, SpriteFrameState *interp);
extern s32 draw_shaded_quad_chain(OrbitingColorParticleBody *initial_state, ObjectPosition *context, SpriteFrameState *data);

/* Creates an object and initializes its position, angle, and state. */
void *create_orbiting_color_particle(s16 x, s16 y, s16 z, s16 angle, s16 vertical_extent, s16 angle_delta, s32 state_word, s16 shift) {
    s16 saved_vertical_extent = vertical_extent;
    s16 saved_angle_delta = angle_delta;
    s16 saved_shift = shift;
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
        transform->angle_z = (s16) (angle + 0x400);
        transform->flags = (u16) (transform->flags | 0xC);
        state->angle = angle;
        state->count = 4;
        state->vertical_extent = (u16) saved_vertical_extent;
        state->target_color.word = state_word;
        state->angle_step = (s16) saved_angle_delta;
        state->shift = (s16) saved_shift;
    }
    return object;
}

extern void MoveImage();

// Updates the wrapped scroll offset and copies its source rectangle to two destinations.
void update_wrapped_texture_scroll(WrappedTextureScrollBody *scroll_state) {
    s16 sourceRect[4];

    {
        s32 destinationX;
        s32 destinationY;
        s32 offsetOrRectValue;
        s32 scrollStepOrSourceY;

        destinationX = 0x270;
        offsetOrRectValue = scroll_state->scroll_offset;
        scrollStepOrSourceY = scroll_state->scroll_step;
        destinationY = 0x100;
        offsetOrRectValue = (offsetOrRectValue - scrollStepOrSourceY) & 0x1F;
        scroll_state->scroll_offset = (u16)offsetOrRectValue;
        offsetOrRectValue = destinationX;
        sourceRect[0] = offsetOrRectValue;
        scrollStepOrSourceY = scroll_state->scroll_offset;
        offsetOrRectValue = 0x10;
        sourceRect[2] = offsetOrRectValue;
        offsetOrRectValue = 0x20;
        sourceRect[3] = offsetOrRectValue;
        scrollStepOrSourceY = scrollStepOrSourceY + 0x140;
        sourceRect[1] = scrollStepOrSourceY;
        MoveImage(sourceRect, destinationX, destinationY, scroll_state);
    }
    MoveImage(sourceRect, 0x270, 0x120);
}

/* Create an object with update_wrapped_texture_scroll as its data pointer and store the supplied value. */
void create_wrapped_texture_scroll(s16 value) {
    ObjectNodeHeader *object;
    WrappedTextureScrollBody *scroll;

    object = allocate_flagged_object_node(0);
    if (object != 0) {
        object->update_callback = update_wrapped_texture_scroll;
        scroll = NODE_BODY(object);
        scroll->scroll_step = value;
    }
}

#ifndef NULL
#define NULL 0
#endif

/* Register the draw and update callbacks against the supplied sprite owner. */
ObjectNodeHeader *create_tracked_effect(ObjectNodeHeader *owner, s16 mode, void *frame_table_slot, void *unused)
{
    ObjectNodeHeader *object;
    TrackedSpriteEffect *fields;
    s16 saved_mode;

    object = allocate_list_node(0x110, &owner->next);
    saved_mode = mode;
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
        fields->mode = saved_mode;
    }
    return object;
}

#ifndef NULL
#define NULL 0
#endif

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
#include "engine/node.h"

/* Mark completion when the referenced object is flagged or the tracked value is zero. */
void retire_effect_when_owner_or_value_ends(TrackedSpriteEffect *effect)
{
    if ((effect->owner->flags & NODE_REMOVE) || *effect->frame_table_slot == 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
