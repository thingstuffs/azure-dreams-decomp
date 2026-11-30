/* Timed target effects, textured quad rendering, scattered fragments, and segment animation. */
#include "shared/gpu_packets.h"
#include "slus.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgte.h"
#include "dungeon/effect/sprite/update_directional_actor_effect.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/sprite.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "dungeon/system.h"

typedef s32 M2C_UNK;

typedef struct S_81988800_4 {
    u8 pad_00[0xA6];
    u16 unk_A6;
    u8 unk_A8;
} S_81988800_4;   /* global in update_directional_actor_effect */


extern M2C_UNK D_80024D58;

extern void apply_attack_power_and_element_effects();

void update_directional_actor_effect(TimedTargetHitSpellBody *state_data, ObjectPosition *position_data);

/* The module's entry pointer: the first word of its read-only data, at the row's own address
 * (retail 0x80024000, the row symbol add_flag_adjusted_target_value).  The phase table of the switch below follows
 * it at 0x80024008 (gcc's .align 3 for jump tables), and the code starts after the table. */
void (*const dungeon_19a8800_entry)(TimedTargetHitSpellBody *, ObjectPosition *) = update_directional_actor_effect;

/* Advance a timed effect sequence, spawning objects and applying the effect to targets. */
void update_directional_actor_effect(TimedTargetHitSpellBody *state_data, ObjectPosition *position_data)
{
    s16 offset[3];
    ObjectNodeHeader *object;
    u8 *work;
    ObjectNodeHeader *caster_node;
    ActorRecord *source;
    void *list_head;
    S_81988800_4 *actor;
    u8 *unused_fields;
    s32 timer;

    timer = (u16)state_data->ticks_left;
    source = state_data->spell.caster;
    timer--;
    state_data->ticks_left = timer;
    caster_node = NODE_HEADER(source);

    switch (state_data->spell.phase) {
    case 0:
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
        position_data->x.v = caster_node->position->x.v;
        position_data->y.v = caster_node->position->y.v;
        position_data->z.v =
            caster_node->position->z.v;
        state_data->spell.phase++;
    case 1:
    {
        TargetFragmentEmitterBody *spawn_data;
        if (*state_data->spell.context & 0x80) {
            actor = (S_81988800_4 *)primary_actor_record;
            state_data->ticks_left = 10;
            actor->unk_A6--;
            actor->unk_A8 = state_data->spell.spell_id;

            object = allocate_list_node(0x302, &scene_object_list_anchor.next);
            if (object != 0) {
                if (resolve_record_orientation_or_fallback(caster_node->sprite->source,
                                  caster_node->sprite, offset, 0) == 0) {
                    offset[2] = 0;
                    offset[1] = 0;
                    offset[0] = 0;
                }
                object->update_callback = update_effect_and_spawn_fragments;
                register_node(object, draw_linked_sprite_effect_quads);
                spawn_data = NODE_BODY(object);
                spawn_data->spell = state_data;

                position_data->x.v =
                    caster_node->position->x.v +
                                      ((s32)offset[0] << 16);
                spawn_data->x.v = position_data->x.v;
                position_data->y.v =
                    caster_node->position->y.v +
                                      ((s32)offset[1] << 16);
                spawn_data->y.v = position_data->y.v;
                position_data->z.v =
                    caster_node->position->z.v +
                                      ((s32)offset[2] << 16);
                spawn_data->z.v = position_data->z.v;
            }
            state_data->spell.phase++;
        }
        break;
    }

    case 2:
    {
        s32 effect_id;
        s32 variant;
        if (state_data->ticks_left <= 0) {
            variant = read_sound_mode_blocking_status(4);
            effect_id = 0x4300;
            if (variant != 2) {
                effect_id = 0x300;
            }
            play_sound_if_enabled(effect_id);
            state_data->ticks_left = 13;
            state_data->spell.phase++;
        }
        break;
    }

    case 3:
    {
        s32 entry_index;
        if (state_data->ticks_left <= 0) {
            object = allocate_list_node(0x302, &scene_object_list_anchor.next);
            if (object != 0) {
                object->update_callback = update_directional_grid_segments;
                register_node(object, &D_80024D58);
                actor = (void *)((u8 *)(&reference_tile_object));
                offset[0] = (primary_actor_record->facing >> 9) & 7;
                work = NODE_BODY(object);
                ((DirectionalGridEffectBody *)work)->origin.vx = (((u8 *)actor)[0x24] << 6) + 0x20;
                ((DirectionalGridEffectBody *)work)->origin.vy = (((u8 *)actor)[0x25] << 6) + 0x20;
                ((DirectionalGridEffectBody *)work)->origin.vz = position_data->z.unsigned_parts.integer;
                for (entry_index = 7; entry_index >= 0; entry_index--) {
                    ((DirectionalGridEffectBody *)work)->entries[entry_index].unk_02 = 0;
                    ((DirectionalGridEffectBody *)work)->entries[entry_index].unk_00 = 0;
                }
                ((DirectionalGridEffectBody *)work)->unk_00 = state_data;
                ((DirectionalGridEffectBody *)work)->stage = 0;
            }
            state_data->ticks_left = 0x3D;
            state_data->spell.phase++;
        }
        break;
    }

    case 4:
    {
        if (state_data->ticks_left == 8) {
            object = primary_actor_record;
            if (object != 0) {

                list_head = object;
                work = ((u8 *)(&reference_tile_object));
loop:
                object = find_eligible_nearby_entry(work[0x24], work[0x25], list_head, object);
                if (object != 0) {
                    if (!(((ActorRecord *)object)->flags1C & 0x2000)) {
                        apply_attack_power_and_element_effects(object, 0x10, state_data->spell.variant, 10,
                                      source->facing, source, 2);
                    }
                    goto loop;
                }
            }
        }

        if ((reference_tile_object.sprite_flags & 0x8000) || state_data->ticks_left < 0) {
            if (state_data->unk_52 & 0x8000) {
                state_data->unk_52 &= 0x7FFF;
            } else {
                g_dungeon_status.active_actor = 0;
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                (*(u16 *)((u8 *)state_data + -2)) |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        }
        break;
    }
    }
}
#include "shared/game_work.h"
#include "shared/vector.h"

typedef struct S_81988C1C_2 {
    union { void * s; u32 u; } unk_00;   /* accessed as both */
} S_81988C1C_2;   /* base in draw_linked_sprite_effect_quads */

typedef struct S_81988C1C_5 {
    u8 pad_00[0xB0];
    u32 unk_B0;
} S_81988C1C_5;   /* (u8 *)index in draw_linked_sprite_effect_quads */

typedef struct S_81988C1C_7 {
    u8 pad_00[0xB0];
    u32 unk_B0;
} S_81988C1C_7;   /* (u8 *)(index + ((S_81988C1C_2 *)base)->unk_00.u) in draw_linked_sprite_effect_quads */

/* Projects linked items into textured quads and adds them to the ordering table. */
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *first_item) {
    u16 world_pos[4];
    ScreenPoint16 screen_points[2];
    s32 projection_scratch;
    TargetFragmentEmitterBody *node = first_item;
    GameWork *render_state = &g_game_work;
    void *screen_base = screen_points;
    ObjectNodeHeader *next_node;

    for (;;) {
        TargetFragmentEmitterBody *item = node;
        void *screen_point;
        s32 point_index;
        u32 depth_index;
        s32 half_width;
        u16 center_z;

        world_pos[0] = item->x.unsigned_parts.integer;
        world_pos[1] = item->y.unsigned_parts.integer;
        center_z = item->z.unsigned_parts.integer;
        world_pos[2] = center_z;
        world_pos[2] = center_z - ((s32)(item->angle << 16) >> 17);

        point_index = 0;
        screen_point = screen_base;
        do {
            depth_index = RotTransPers(world_pos, screen_point, &projection_scratch, &projection_scratch) - 8;
            screen_point = (u8 *)screen_point + 4;
            point_index++;
            world_pos[2] += item->angle;
        } while (point_index < 2);

        half_width = (screen_points[0].vy - screen_points[1].vy) >> 1;
        if (depth_index < 0x1E0U) {
            GpuContext *packet_pool;
            POLY_FT4 *packet;
            register u8 tex_v;
            u8 tex_u;
            u8 tex_width;
            u16 screen_coord;
            u32 ot_slot;
            u32 depth_offset;
            u32 addr_mask = 0;
            u32 color_or_tag_mask = 0;

            packet_pool = render_state->draw_buffer;
            packet = packet_pool->packetCursor;
            packet_pool->packetCursor = (u8 *)packet + 0x34;
            /* BYTES: writes the packed color and command together. */
            *(s32 *)&packet->r0 = 0xA0A0A0;
            SetPolyFT4(packet);
            SetSemiTrans(packet, 1);

            packet->tpage = item->tpage;
            packet->clut = item->clut;
            screen_coord = screen_points[0].vx + half_width;
            packet->x1 = screen_coord;
            packet->x0 = screen_coord;
            screen_coord = screen_points[0].vx - half_width;
            packet->x3 = screen_coord;
            packet->x2 = screen_coord;
            screen_coord = screen_points[0].vy;
            packet->y2 = screen_coord;
            packet->y0 = screen_coord;
            screen_coord = screen_points[1].vy;
            packet->y3 = screen_coord;
            packet->y1 = screen_coord;

            tex_u = (u8)item->tex_u;
            addr_mask = 0xFFFFFF;
            packet->u1 = tex_u;
            packet->u0 = tex_u;
            tex_width = (u8)item->size_a;
            tex_u += tex_width;
            packet->u3 = tex_u;
            packet->u2 = tex_u;
            tex_v = (u8)item->tex_v;
            depth_offset = depth_index << 2;
            packet->v2 = tex_v;
            packet->v0 = tex_v;
            tex_v += (u8)item->size_b;
            color_or_tag_mask = 0xFF000000;
            packet->v3 = tex_v;
            packet->v1 = tex_v;

            packet->tag =
                (packet->tag & color_or_tag_mask) |
                (((S_81988C1C_7 *)((u8 *)(depth_offset + *(u32 *)&render_state->draw_buffer)))->unk_B0 & addr_mask);
            ot_slot = depth_offset + (u32)render_state->draw_buffer;
            ((S_81988C1C_5 *)((u8 *)ot_slot))->unk_B0 =
                (((S_81988C1C_5 *)((u8 *)ot_slot))->unk_B0 & color_or_tag_mask) |
                ((u32)packet & addr_mask);
        }

        next_node = NODE_HEADER(node)->chain_next;
        if (next_node == 0) {
            break;
        }
        node = NODE_BODY(next_node);
    }

    return 0;
}
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"








#include "dungeon/effect/sprite/directional_entries.h"

/* Moves an animated effect toward the actor's sprite offset and emits randomized fragments until it ends. */
void update_effect_and_spawn_fragments(TargetFragmentEmitterBody *obj)
{
    s16 hit[3];
    s32 state_count;
    s32 count;
    ObjectNodeHeader *effect;
    FragmentSpawningEffectBody *fragment;
    SpriteFrameState *child;
    void *callback;
    SpriteSourceEntry *resource;
    TileObject *call_data;
    s32 state;

    obj->age++;
    obj->spell->unk_52 |= 0x8000;
    state_count = -1;

    state = obj->phase;
    switch (state) {
    case 0:
        obj->tpage = GetTPage(0, 1, 0x2C0, 0x100);
        obj->clut = GetClut(0x80, 0x1F7);
        obj->size_b = 0x1F;
        obj->size_a = 0x1F;
        obj->age = 0;
        obj->angle = 0x30;
        obj->phase++;
    case 1:
        state_count = 14;
        if (resolve_record_orientation_or_fallback(((void *)reference_tile_object.sprite_source), &reference_tile_object, hit, 0)) {
            obj->x.v += (hit[0] + view_reference_entity.x.w.i - obj->x.w.i) << 14;
            obj->y.v += (hit[1] + view_reference_entity.y.w.i - obj->y.w.i) << 14;
            obj->z.v += (hit[2] + view_reference_entity.z.w.i - obj->z.w.i) << 14;
            obj->z.v -= rsin((obj->age << 11) / 10) << 9;
        }
        if (obj->age >= 10) {
            obj->timer = 0x10;
            obj->phase++;
        }
        break;
    case 2:
        state_count = 9;
        if (obj->age >= 11) {
            state_count = 4;
        }
        obj->angle += 2;
        if (resolve_record_orientation_or_fallback(((void *)reference_tile_object.sprite_source), &reference_tile_object, hit, 0)) {
            obj->x.v += (hit[0] + view_reference_entity.x.w.i - obj->x.w.i) << 15;
            obj->y.v += (hit[1] + view_reference_entity.y.w.i - obj->y.w.i) << 15;
            obj->z.v += (hit[2] + view_reference_entity.z.w.i - obj->z.w.i) << 15;
        }
        if (obj->age >= 13) {
            obj->age = 8;
        }
        obj->timer--;
        if (obj->timer <= 0 && obj->age == 12) {
            obj->phase++;
        }
        break;
    case 3:
        state_count = 5;
        if (obj->age == 15) {
            NODE_HEADER(obj)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }

    count = state_count;

    obj->tex_u = (obj->age & 3) << 5;
    obj->tex_v = ((s16)obj->age >> 2) * 32 + 0x80;

    if (count < 0) {
        return;
    }

    callback = mark_referenced_object_and_update_flags;
    resource = directional_sprite_entries;
    do {
        effect = allocate_list_node(0x312, &scene_object_list_anchor.next);
        if (effect != 0) {
            effect->update_callback = callback;
            fragment = NODE_BODY(effect);
            register_node(effect, project_sprite_chain);
            child = effect->sprite;

            effect->position->x.v = obj->x.v +
                (((rand() & 0x3FF) - 0x1FF) << 12);
            effect->position->y.v = obj->y.v +
                (((rand() & 0x3FF) - 0x1FF) << 12);
            effect->position->z.v = obj->z.v +
                (((rand() & 0x3FF) - 0x1FF) << 11);

            child->scale_y = 0x1000;
            child->scale_x = 0x1000;
            child->tpage_abr = 0x60;
            child->frame_entry = resource;
            child->flags |= 0xC;
            child->source = resource->source;
            child->unk_04 = 0;
            child->frame_ticks = 0;
            child->color.word = 0x00808080;
            fragment->spell = obj->spell;
            fragment->state = 0;
        }
    } while (--count >= 0);
}

/* Marks the referenced object and updates entry and global flags based on target status. */
void mark_referenced_object_and_update_flags(FragmentSpawningEffectBody *entry, void *unused, SpriteFrameState *target) {
    TimedTargetHitSpellBody *object;

    object = entry->spell;
    object->unk_52 =
        (u16)(object->unk_52 | 0x8000);
    advance_sprite_animation_and_textures(target);
    if (target->flags & 0x6000) {
        NODE_HEADER(entry)->flags |= NODE_REMOVE;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}


typedef struct S_80024B20_5 {
    u8 pad_00[0x14A0];
    u32 unk_14A0;
} S_80024B20_5;   /* page in update_directional_grid_segments */

/* Updates an eight-segment effect's samples, motion, color, and lifetime. */
void update_directional_grid_segments(DirectionalGridEffectBody *effect) {
    s32 segment_index;
    u16 state;
    s32 base_speed;
    segment_index = 0;
    do {
        effect->entries[segment_index].unk_00 = effect->entries[segment_index + 1].unk_00;
        segment_index++;
    } while (segment_index < 7);

    for (segment_index = 7; segment_index >= 0; segment_index--) {
        effect->entries[segment_index].unk_02 += effect->entries[segment_index].unk_04;
    }

    effect->stage_ticks = effect->stage_ticks - 1;
    switch (effect->stage) {
    case 0:
        effect->stage_ticks = 0;
        effect->color = 0;
        effect->stage = effect->stage + 1;
                        /* fallthrough */
    case 1:
    {
        s32 color = effect->color;
        s32 phase = effect->stage_ticks;
        color += 0xC0C0C;
        effect->color = color;
        effect->entries[7].unk_00 = rsin(phase << 9) >> 7;
        if (effect->color > 0x60605F) {
            effect->stage_ticks = 0x38;
            effect->stage++;
            return;
        }
        return;
    }
    case 2:
    {
        segment_index = 7;
        base_speed = 0xD0;
        do {
            s32 index_squared = segment_index * segment_index;
            s32 speed_bias;
            speed_bias = base_speed - (u16)effect->stage_ticks;
            base_speed -= 0x18;
            effect->entries[segment_index].unk_04 = speed_bias + ((index_squared >> 2) * 0x14);
            segment_index--;
        } while (segment_index >= 0);
    }
        {
            s32 gap_limit;
            segment_index = 6;
            gap_limit = 0x160;
            while (segment_index >= 0) {
                s16 next_angle = effect->entries[segment_index + 1].unk_02;
                s16 angle = effect->entries[segment_index].unk_02;

                if (gap_limit < next_angle - angle) {
                    effect->entries[segment_index].unk_02 = angle + (gap_limit + (gap_limit >> 1));
                }
                gap_limit -= 0x10;
                segment_index--;
            }
        }
        if (effect->stage_ticks < 8) {
            effect->color += (s32)0xFFF3F3F4;
        }
        if (effect->stage_ticks <= 0) {
            state = effect->stage;
            state++;
            effect->stage = state;
            return;
        }
        return;
    case 3:
    {
        u32 globals_base = 0x80080000;
        NODE_HEADER(effect)->flags |= 0x8000;
        ((S_80024B20_5 *)globals_base)->unk_14A0 |= 0x8000;
    }
        return;
    default:
        return;
    }
}
