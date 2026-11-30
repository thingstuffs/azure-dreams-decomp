#include "shared/gpu_packets.h"
#include "common.h"
#include "sdk/libc.h"
/* Timed target effects, jittered intermediate points, and linked trail quad rendering. */
#include "modules/dungeon_ovl_19c6800.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite/moving_entries.h"

typedef struct AttackSequenceController {
    void *unk_00;
    void *unk_04;
    u8 spell_id;
    u8 spell_variant;
    s16 phase;
    u8 pad_0C[0x44];
    s16 phase_timer;
    u16 child_activity; /* every child update sets bit 0x8000; the last phase clears it and
                                             * waits until a tick passes with it clear */
} AttackSequenceController;


typedef struct S_func_819A6800_3 {
    u8 pad_00[0x60];
    union { void *p; u32 u; } unk_60;
    u8 pad_64[0x0E];
    u8 unk_72;
    u8 unk_73;
} S_func_819A6800_3;

typedef struct S_func_819A6800_4 {
    u8 pad_00[0x2A];
    s16 unk_2A;
    u8 pad_2C[0x7A];
    u16 unk_A6;
    u8 unk_A8;
    u8 pad_A9[0x4B];
    u32 unk_F4;
    u8 pad_F8[0x0A];
    u8 unk_102;
} S_func_819A6800_4;


typedef struct S_func_819A6800_6 {
    u16 unk_00;
} S_func_819A6800_6;

extern u32 D_800814A0[];

extern void apply_attack_power_and_element_effects(void *, s32, s32, s32, s32, void *, s32);

/* The module's entry pointer: the first word of its read-only data, at the row's own address
 * (retail 0x80024000, the row symbol add_flag_adjusted_target_value).  The state table of the switch below follows
 * it at 0x80024008 (gcc's .align 3 for jump tables), and the code starts after the table. */

void (*const dungeon_19c6800_entry)(void *, void *) = run_jittered_point_sequence;


/* Runs a timed object creation sequence with visual effects and final cleanup. */
void run_jittered_point_sequence(AttackSequenceController *sequence, void *out_position_arg)
{
    ObjectPosition *out_position = out_position_arg;
    S_func_819A6800_3 *owner = sequence->unk_00;
    SpriteFrameState *owner_sprite = NODE_HEADER(owner)->sprite;
    ObjectNodeHeader *record;
    ObjectNodeHeader *owner_object = NODE_HEADER(owner);
    u16 timer;
    s32 state;
    ObjectNodeHeader *new_object;
    void *target_body;
    S_func_819A6800_4 *counter_object;
    s16 position_offset[3];
    JitteredPointSequenceBody *effect_data;
    SpriteFrameState *sprite;
    u8 *global_slot;
    S_func_819A6800_4 *global_object;
    PlayerRecord *reloaded_object;

    timer = sequence->phase_timer - 1;
    state = sequence->phase;
    sequence->phase_timer = timer;
    switch (state) {
    case 0:
        global_slot = (u8 *)&D_800814A0[2];
        global_object = *(void **)global_slot;
        global_object->unk_102 = 1;
        reloaded_object = *(void **)global_slot;
        reloaded_object->trail_sprite_source = 0;

        out_position->x.v = owner_object->position->x.v;
        out_position->y.v = owner_object->position->y.v;
        out_position->z.v = owner_object->position->z.v;

        target_body = scan_actor_along_heading(&reloaded_object->actor,
                                   reference_tile_object.tile_position.parts.tile_x,
                                   reference_tile_object.tile_position.parts.tile_y,
                                   reloaded_object->actor.facing,
                                   7);
        owner->unk_60.p = target_body;
        if (target_body == 0) {
            owner->unk_72 = owner_sprite->tile_x;
            owner->unk_73 = owner_sprite->tile_y;
        } else {
            sprite = NODE_HEADER(target_body)->sprite;
            owner->unk_72 = sprite->tile_x;
            owner->unk_73 = sprite->tile_y;
        }

        sequence->phase++;
    case 1:
        if ((((S_func_819A6800_6 *)(sequence->unk_04))->unk_00 & 0x80) == 0) {
            return;
        }

        counter_object = (S_func_819A6800_4 *)primary_actor_record;
        sequence->phase_timer = 10;
        counter_object->unk_A6--;
        counter_object->unk_A8 = sequence->spell_id;
        new_object = allocate_list_node(0x312, &scene_object_list_anchor.next);
        record = new_object;
        if (record != 0) {
            if (resolve_record_orientation_or_fallback(owner_object->sprite->source,
                              owner_object->sprite, position_offset, 0) == 0) {
                position_offset[2] = 0;
                position_offset[1] = 0;
                position_offset[0] = 0;
            }
            record->update_callback = advance_target_chasing_emitter;
            register_node(record, project_sprite_chain);
            sprite = record->sprite;

            record->position->x.v =
                owner_object->position->x.v + ((s32)position_offset[0] << 16);
            record->position->y.v =
                owner_object->position->y.v + ((s32)position_offset[1] << 16);
            record->position->z.v =
                owner_object->position->z.v + ((s32)position_offset[2] << 16);

            effect_data = NODE_BODY(record);
            effect_data->origin.vx = (u16)record->position->x.w.i;
            effect_data->origin.vy = (u16)record->position->y.w.i;
            effect_data->origin.vz = (u16)record->position->z.w.i;

            sprite->scale_y = 0x1000;
            sprite->scale_x = 0x1000;
            sprite->tpage_abr = 0x20;
            sprite->flags |= 0x0C;
            sprite->frame_entry = moving_sprite_entries;
            sprite->source = moving_sprite_entries[0].source;
            sprite->unk_04 = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = 0x00606060;
            effect_data->owner = sequence;
            effect_data->stage = 0;
        }
        sequence->phase++;
        return;

    case 2:
        if (sequence->phase_timer > 0) {
            return;
        }
        {
            s32 mode = read_sound_mode_blocking_status(4);
            if (mode != 2) {
                mode = 0x300;
            } else {
                mode = 0x4300;
            }
            play_sound_if_enabled(mode);
        }
        {
            u16 next_state = sequence->phase;
            u16 ticks;
            ticks = 10;
            sequence->phase_timer = ticks;
            sequence->phase = next_state + 1;
        }
        return;

    case 3:
    {
        s16 timer_left = sequence->phase_timer;
        if (timer_left == 7) {
            if (owner->unk_60.p != 0) {
                record = allocate_list_node(0x302, &scene_object_list_anchor.next);
                if (record != 0) {
                    SpriteTrailBody *child_data = NODE_BODY(record);
                    void *target_object;
                    record->update_callback = update_jittered_effect_points;
                    register_node(record, draw_chained_trail_quads);
                    target_object = owner->unk_60.p;
                    child_data->phase = 0;
                    child_data->anim_frame = 0;
                    child_data->tex_height = 0x1F;
                    child_data->tex_width = 0x1F;
                    child_data->target = target_object;
                    child_data->tpage = GetTPage(0, 1, 0x2C0, 0x100);
                    child_data->clut = GetClut(0x60, 0x1F8);
                    child_data->color = 0x00404040;
                    child_data->owner = sequence;
                }
            }
        }
    }
        if (sequence->phase_timer == 4) {
            apply_attack_power_and_element_effects(owner->unk_60.p,
                          10,
                          sequence->spell_variant,
                          12,
                          primary_actor_record->facing,
                          owner,
                          2);
        }
        if ((reference_tile_object.sprite_flags & 0x8000) == 0 &&
            sequence->phase_timer >= 0) {
            return;
        }
        {
            u16 next_state5 = sequence->phase;
            u16 cleanup_delay;
            cleanup_delay = 20;
            sequence->phase_timer = cleanup_delay;
            sequence->phase = next_state5 + 1;
        }
        return;

    case 4:
        if (sequence->phase_timer > 0) {
            return;
        }
        sequence->phase++;
        return;

    case 5:
    {
        s16 signed_flags = sequence->child_activity;
        u16 flags = sequence->child_activity;
        if ((signed_flags & 0x8000) != 0) {
            sequence->child_activity = flags & 0x7FFF;
            return;
        }
    }
        {
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        NODE_HEADER(sequence)->flags |= 0x8000;
        D_800814A0[0] |= 0x8000;

        return;
    }
}

#include "shared/entity_objects.h"
#include "shared/object_flags.h"









/* cfail-repair: tf7-phase1-cache-v3 */
s32 rsin(s32, s16 *); /* extern */

/* Move toward the target while spawning effects, then mark the sequence complete. */
void advance_target_chasing_emitter(void *object, ObjectPosition *position, SpriteFrameState *context) {
    s16 target_pos[3];
    s16 phase;
    s32 effects_left;
    SpriteTrailBody *effect_data;
    ObjectNodeHeader *effect;
    AttackSequenceController *owner;

    owner = ((JitteredPointSequenceBody *)object)->owner;
    ((JitteredPointSequenceBody *)object)->stage_ticks = (u16) (((JitteredPointSequenceBody *)object)->stage_ticks - 1);
    owner->child_activity = (u16) (owner->child_activity | 0x8000);
    phase = ((JitteredPointSequenceBody *)object)->stage;
    switch (phase) {
    case 0:
        ((JitteredPointSequenceBody *)object)->stage_ticks = 0xAU;
        ((JitteredPointSequenceBody *)object)->stage = (s16) ((u16) ((JitteredPointSequenceBody *)object)->stage + 1);
                        /* fall through */
    case 1:
        if (resolve_record_orientation_or_fallback(reference_tile_object.sprite_source, ((s32 *)(&reference_tile_object)), target_pos, 0) != 0) {
            advance_sprite_animation_and_textures(context);
            position->x.v = (s32) (position->x.v + (((target_pos[0] + view_reference_entity.x.w.i)
                - position->x.w.i) << 0xE));
            position->y.v = (s32) (position->y.v + (((target_pos[1] + view_reference_entity.y.w.i)
                - position->y.w.i) << 0xE));
            position->z.v = (s32) (position->z.v + (((target_pos[2] + view_reference_entity.z.w.i)
                - position->z.w.i) << 0xE));
            effects_left = 0;
            position->z.v = (s32) (position->z.v
                - (rsin(((s16) ((JitteredPointSequenceBody *)object)->stage_ticks << 0xB) / 10, ((s16 *)(&view_reference_entity))) << 9));
            do {
                effect = allocate_list_node(0x302, &scene_object_list_anchor.next);
                effect_data = NODE_BODY(effect);
                if (effect != 0) {
                    effect->update_callback = update_randomized_intermediate_points;
                    effect_data->phase = 0;
                    effect_data->anim_frame = (u16)(s16) ((rand() & 3) + 2);
                    effect_data->tex_height = 0x1F;
                    effect_data->tex_width = 0x1F;
                    effect_data->tpage = GetTPage(0, 1, 0x2C0, 0x100);
                    effect_data->color = 0x404040;
                    memcpy(&effect_data->points[0], &((JitteredPointSequenceBody *)object)->origin, sizeof(effect_data->points[0]));
                    effect_data->points[4].vx = (u16) position->x.w.i;
                    effect_data->points[4].vy = (u16) position->y.w.i;
                    effect_data->points[4].vz = (u16) position->z.w.i;
                    effect_data->owner = ((JitteredPointSequenceBody *)object)->owner;
                }
                effects_left -= 1;
            } while (effects_left >= 0);
        }
        if ((s16) ((JitteredPointSequenceBody *)object)->stage_ticks <= 0) {
            ((JitteredPointSequenceBody *)object)->stage_ticks = 8U;
            ((JitteredPointSequenceBody *)object)->stage = (s16) ((u16) ((JitteredPointSequenceBody *)object)->stage + 1);
        }
        break;
    case 2:
        if (resolve_record_orientation_or_fallback(reference_tile_object.sprite_source, ((s32 *)(&reference_tile_object)), target_pos, 0) != 0) {
            advance_sprite_animation_and_textures(context);
            position->x.v = (s32) (position->x.v + (((target_pos[0] + view_reference_entity.x.w.i)
                - position->x.w.i) << 0xF));
            position->y.v = (s32) (position->y.v + (((target_pos[1] + view_reference_entity.y.w.i)
                - position->y.w.i) << 0xF));
            position->z.v = (s32) (position->z.v + (((target_pos[2] + view_reference_entity.z.w.i)
                - position->z.w.i) << 0xF));
        }
        if ((s16) ((JitteredPointSequenceBody *)object)->stage_ticks <= 0) {
            NODE_HEADER(object)->flags = (u16) (NODE_HEADER(object)->flags | 0x8000);
            object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
        }
        break;
    }
}

#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"




/* true base 0x80024810 (delta 0x7E65D800) */

/* Update the effect's jittered points between endpoints and advance its animation. */
void update_jittered_effect_points(SpriteTrailBody *effect) {
    u16 coord_delta[3];
    s32 phase;
    s32 point_index;

    AttackSequenceController *owner;
    ObjectNodeHeader *target;

    owner = effect->owner;
    target = NODE_HEADER(effect->target);
    owner->child_activity = (u16) (owner->child_activity | 0x8000);
    effect->points[4].vx = target->position->x.unsigned_parts.integer;
    effect->points[4].vy = target->position->y.unsigned_parts.integer;
    effect->points[4].vz = (s16) (target->position->z.unsigned_parts.integer - 0x20);
    effect->points[0].vx = view_reference_entity.x.w.i;
    effect->points[0].vy = view_reference_entity.y.w.i;
    effect->points[0].vz = view_reference_entity.z.w.i;
    if (resolve_record_orientation_or_fallback(reference_tile_object.sprite_source, ((s32 *)(&reference_tile_object)), coord_delta, 0) != 0) {
        effect->points[0].vx = (effect->points[0].vx + coord_delta[0]);
        effect->points[0].vy = (effect->points[0].vy + coord_delta[1]);
        effect->points[0].vz = (effect->points[0].vz + coord_delta[2]);
    }
    coord_delta[0] = (u16) ((s32) (effect->points[4].vx - effect->points[0].vx)
        >> 2);
    point_index = 1;
    coord_delta[1] = (u16) ((s32) (effect->points[4].vy - effect->points[0].vy)
        >> 2);
    coord_delta[2] = (u16) ((s32) (effect->points[4].vz - effect->points[0].vz) >> 2);
    do {
        effect->points[point_index].vx = (s16) ((effect->points[0].vx
            + ((s16) coord_delta[0] * point_index) + (rand() & 0x3F)) - 0x20);
        effect->points[point_index].vy = (s16) ((effect->points[0].vy
            + ((s16) coord_delta[1] * point_index) + (rand() & 0x3F)) - 0x20);
        effect->points[point_index].vz = (s16) ((effect->points[0].vz
            + ((s16) coord_delta[2] * point_index)) - (rand() & 0x3F));
        point_index += 1;
    } while (point_index < 4);
    effect->tex_u = (s16) (((effect->anim_frame & 3) << 5) + 0x80);
    effect->tex_v = (s16) (((s32) (effect->anim_frame << 0x10) >> 0x12) << 5);
    phase = effect->phase;
    switch (phase) {
    case 0:
        effect->points[4].vx = (effect->points[0].vx
            + ((s32) (effect->points[4].vx - effect->points[0].vx) >> 1));
        effect->points[4].vy = (effect->points[0].vy
            + ((s32) (effect->points[4].vy - effect->points[0].vy) >> 1));
        effect->points[4].vz = (s16) (effect->points[0].vz
            + ((s32) (effect->points[4].vz - effect->points[0].vz) >> 1));
        effect->phase = (s16) ((u16) effect->phase + 1);
                        /* fallthrough */
    case 1:
        if ((s16) effect->anim_frame >= 6) {
            effect->anim_frame = 2U;
            effect->phase = (s16) ((u16) effect->phase + 1);
        }
        break;
    case 2:
        if ((s16) effect->anim_frame >= 8) {
            NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | 0x8000);
            object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
        }
        break;
    }
    effect->anim_frame = (u16) (effect->anim_frame + 1);
}


#include "shared/game_work.h"
s32 RotTransPers(void *, s32 *, s32 *, s32 *);
void transform_rotated_vertices();
typedef struct
{
    u16 x;
    u16 y;
    u16 z;
    u16 pad;
}
E_SVEC;
typedef union
{
    s32 word;
    struct { u16 x; u16 y; } half;
}
E_DVEC;
typedef struct
{
    void *p0;
    void *p1;
    s16 f08;
    s16 f0A;
    u16 f0C;
    s16 f0E;
    s16 f10;
    s16 f12;
    s16 f14;
    s16 f16;
    s16 f18;
    s16 f1A;
    s32 f1C;
}
E_PRIM;
/* Emit each chain node's four trail quads into the display list, depth-sorted into the OT. */
s32 draw_chained_trail_quads(SpriteTrailBody *node)
{
    E_SVEC scratch;
    s32 otz[6];
    E_DVEC sxy[6];
    E_PRIM prim;
    s32 p;
    s32 i;
    s32 mid_otz;
    GameWork *base;
    POLY_FT4 *poly;
    ObjectNodeHeader *next;
    SpriteTrailBody *obj;
    int dy;
    u8 colour_a;
    u8 colour_b;
    u8 colour_c;
    u8 colour_d;
    base = &g_game_work;
    do {
        obj = node;
        i = 4;
        do {
            otz[i] = (s32) (RotTransPers(&obj->points[i], &sxy[i].word, &p, &p) - 8);
            i -= 1;
        }
        while (i >= 0);
        scratch.x = (u16)obj->points[0].vx;
        scratch.y = (u16)obj->points[0].vy;
        scratch.z = (u16)((u16)obj->points[0].vz + 0x30);
        RotTransPers(&scratch, &sxy[5].word, &p, &p);
        scratch.x = 0;
        scratch.z = 0;
        prim.p1 = &scratch;
        prim.p0 = &scratch;
        prim.f0A = 0;
        prim.f08 = 0;
        prim.f14 = 0;
        prim.f12 = 0;
        prim.f10 = 0;
        prim.f1A = 0;
        prim.f18 = 1;
        dy = (s16) sxy[0].half.y;
        dy = dy - ((s16) sxy[5].half.y);
        scratch.y = (u16) abs((s32) dy);
        prim.f0C = ((u16)(base->view.camera_rotation.parts.viewAngle));
        transform_rotated_vertices(&prim, (s16) sxy[5].half.y);
        for (i = 0; i < 4; i++) {
            poly = base->draw_buffer->packetCursor;
            base->draw_buffer->packetCursor = poly + 1;
            *(u32 *)&poly->r0 = obj->color;
            SetPolyFT4(poly);
            SetSemiTrans(poly, 1);
            poly->tpage = obj->tpage;
            poly->clut = obj->clut;
            poly->x0 = (s16) (sxy[i].half.x - scratch.x);
            poly->x1 = (s16) (sxy[i + 1].half.x - scratch.x);
            poly->x2 = (s16) (sxy[i].half.x + scratch.x);
            poly->x3 = (s16) (sxy[i + 1].half.x + scratch.x);
            poly->y0 = (s16) (sxy[i].half.y - scratch.y);
            poly->y2 = (s16) (sxy[i].half.y + scratch.y);
            poly->y1 = (s16) (sxy[i + 1].half.y - scratch.y);
            poly->y3 = (s16) (sxy[i + 1].half.y + scratch.y);
            colour_a = (u8)obj->tex_u;
            poly->u2 = colour_a;
            poly->u0 = colour_a;
            colour_b = (u8)(colour_a + (u8)obj->tex_width);
            poly->u3 = colour_b;
            poly->u1 = colour_b;
            colour_c = (u8)obj->tex_v;
            poly->v3 = colour_c;
            poly->v2 = colour_c;
            colour_d = (u8)(colour_c + (u8)obj->tex_height);
            poly->v1 = colour_d;
            poly->v0 = colour_d;
            mid_otz = (s32) ((otz[i] + otz[i + 1]) >> 1);
            p = mid_otz;
            if (((u32) mid_otz) < 0x1E0U) {
                u32 low_mask = 0xFFFFFF;
                u32 high_mask = 0xFF000000;
                poly->tag = (s32)((poly->tag & high_mask)
                    | ((base->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE)[mid_otz] & low_mask));
                (base->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE)[mid_otz] =
                    (s32)(((base->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE)[mid_otz] & high_mask)
                        | ((s32)poly & low_mask));
            }
        }

        next = NODE_HEADER(node)->chain_next;
        if (next == 0) {
            break;
        }
        node = NODE_BODY(next);
    }
    while (1);
    return 0;
}










/* Update randomized intermediate points and advance the effect state. */
void update_randomized_intermediate_points(SpriteTrailBody *self)
{
    s16 point_step[3];
    s32 state;
    s32 point_index;
    void *object_base;
    AttackSequenceController *linked_object;
    void *message;

    linked_object = self->owner;
    linked_object->child_activity |= 0x8000;

    point_step[0] = (self->points[4].vx - self->points[0].vx) >> 2;
    point_step[1] = (self->points[4].vy - self->points[0].vy) >> 2;
    point_step[2] = (self->points[4].vz - self->points[0].vz) >> 2;
    point_index = 1;

    do {
        self->points[point_index].vx = (u16)self->points[0].vx + point_step[0] * point_index
        + (rand() & 0x3F) - 0x20;
        self->points[point_index].vy = (u16)self->points[0].vy + point_step[1] * point_index
        + (rand() & 0x3F) - 0x20;
        self->points[point_index].vz = (u16)self->points[0].vz + point_step[2] * point_index
        - (rand() & 0x3F);
        point_index++;
    } while (point_index < 4);

    self->tex_u = ((self->anim_frame & 3) << 5) + 0x80;
    state = self->phase;
    self->tex_v = ((s16)self->anim_frame >> 2) << 5;

    switch (state) {
    case 0:
        object_base = NODE_HEADER(self);
        message = draw_chained_trail_quads;

        register_node(object_base, message);
    case 1:
        self->anim_frame = (rand() & 3) + 2;
        self->color += 0xFFF7F7F8;
        self->clut = GetClut((rand() & 0xF) << 4, 0x1F8);
        self->phase = (s16)((u16)self->phase + 1);
        return;
    case 2:
        NODE_HEADER(self)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }
}
