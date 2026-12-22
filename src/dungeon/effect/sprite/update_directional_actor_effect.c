/* Timed target effects, textured quad rendering, scattered fragments, and segment animation. */
#include "dungeon/effect/sprite/update_directional_actor_effect.h"
#include "dungeon/effect/screen.h"
#include "shared/gpu_packets.h"
#include "slus.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/sprite.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "shared/game_work.h"
#include "shared/vector.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/sprite/directional_entries.h"

typedef s32 M2C_UNK;


s32 D_80024D58(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* The module's entry pointer, the first word of its read-only data. The phase table of the switch below
 * follows it, and then the code. */
void (*const dungeon_19a8800_entry)(TimedTargetHitSpellBody *, ObjectPosition *) = update_fragment_grid_area_strike_spell;

/* Advance a timed effect sequence, spawning objects and applying the effect to targets. */
void update_fragment_grid_area_strike_spell(TimedTargetHitSpellBody *state_data, ObjectPosition *position_data)
{
    SVECTOR offset;
    ObjectNodeHeader *object;
    DirectionalGridEffectBody *grid_or_sprite;
    ObjectNodeHeader *caster_node;
    ActorRecord *source;
    ActorRecord *actor;
    void *actor_or_sprite;
    SpriteFrameState *tile;

    source = state_data->spell.caster; state_data->ticks_left--;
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
    /* fallthrough */
    case 1:
    {
        TargetFragmentEmitterBody *spawn_data;
        if (*state_data->spell.context & 0x80) {
            actor_or_sprite = primary_actor_record;
            actor = actor_or_sprite;
            state_data->ticks_left = 10;
            actor->action_data.halves.high--;
            actor->tail.player.attack_spell_id = state_data->spell.spell_id;

            object = allocate_list_node(0x302, &scene_object_list_anchor.next);
            if (object != 0) {
                if (resolve_record_orientation_or_fallback(caster_node->sprite->source,
                                  caster_node->sprite, &offset, 0) == 0) {
                    offset.vx = offset.vy = offset.vz = 0;
                }
                object->update_callback = update_effect_and_spawn_fragments;
                register_node(object, draw_linked_sprite_effect_quads);
                spawn_data = NODE_BODY(object);
                spawn_data->spell = state_data;

                position_data->x.v =
                    caster_node->position->x.v +
                                      ((s32)offset.vx << 16);
                spawn_data->x.v = position_data->x.v;
                position_data->y.v =
                    caster_node->position->y.v +
                                      ((s32)offset.vy << 16);
                spawn_data->y.v = position_data->y.v;
                position_data->z.v =
                    caster_node->position->z.v +
                                      ((s32)offset.vz << 16);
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
                register_node(object, D_80024D58);
                actor_or_sprite = &reference_tile_object;
                tile = actor_or_sprite;
                offset.vx = (primary_actor_record->facing >> 9) & 7;
                grid_or_sprite = NODE_BODY(object);
                grid_or_sprite->origin.vx = (tile->tile_x << 6) + 0x20;
                grid_or_sprite->origin.vy = (tile->tile_y << 6) + 0x20;
                grid_or_sprite->origin.vz = position_data->z.w.i;
                for (entry_index = 7; entry_index >= 0; entry_index--) {
                    grid_or_sprite->entries[entry_index].angle = 0;
                    grid_or_sprite->entries[entry_index].height = 0;
                }
                grid_or_sprite->unk_00 = state_data;
                grid_or_sprite->stage = 0;
            }
            state_data->ticks_left = 0x3D;
            state_data->spell.phase++;
        }
        break;
    }

    case 4:
    {
        if (state_data->ticks_left == 8) {
            ActorRecord *target = primary_actor_record;
            if (target != 0) {

                ActorRecord *list_head = target;
                grid_or_sprite = (DirectionalGridEffectBody *)&reference_tile_object;
loop:
                target = find_eligible_nearby_entry(((SpriteFrameState *)grid_or_sprite)->tile_x,
                    ((SpriteFrameState *)grid_or_sprite)->tile_y, list_head, target);
                if (target != 0) {
                    if (!(target->flags1C & ACTOR_PLAYER_SIDE)) {
                        apply_attack_power_and_element_effects(target, 0x10, state_data->spell.variant, 10,
                                      source->facing, source, 2);
                    }
                    goto loop;
                }
            }
        }

        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) || state_data->ticks_left < 0) {
            if (state_data->child_active_flags & 0x8000) {
                state_data->child_active_flags &= 0x7FFF;
            } else {
                g_dungeon_status.active_actor = 0;
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                NODE_MARK_REMOVE(state_data);
            }
        }
        break;
    }
    }
}


/* Projects linked items into textured quads and adds them to the ordering table. */
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *first_item) {
    SVECTOR world_pos;
    ScreenPoint16 screen_points[2];
    s32 projection_scratch;
    TargetFragmentEmitterBody *node = first_item;
    GameWork *render_state = &g_game_work;
    s32 *screen_base = (s32 *)screen_points;
    ObjectNodeHeader *next_node;

    for (;;) {
        TargetFragmentEmitterBody *item = node;
        s32 *screen_point;
        s32 point_index;
        u32 depth_index;
        s32 half_width;
        u16 center_z;

        world_pos.vx = item->x.w.i;
        world_pos.vy = item->y.w.i;
        center_z = item->z.w.i;
        world_pos.vz = center_z;
        world_pos.vz = center_z - ((s16)item->angle >> 1);

        point_index = 0;
        screen_point = screen_base;
        while (point_index < 2) {
            depth_index = RotTransPers(&world_pos, screen_point, &projection_scratch, &projection_scratch) - 8;
            screen_point++;
            point_index++;
            world_pos.vz += item->angle;
        }

        half_width = (screen_points[0].vy - screen_points[1].vy) >> 1;
        if (depth_index < 0x1E0U) {
            GpuContext *packet_pool;
            POLY_FT4 *packet;
            u8 tex_v;
            u8 tex_u;
            u8 tex_width;
            u16 screen_coord;
            u32 addr_mask = 0;
            u32 depth_offset;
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
            packet->x0 = packet->x1 = screen_coord;
            screen_coord = screen_points[0].vx - half_width;
            packet->x2 = packet->x3 = screen_coord;
            screen_coord = screen_points[0].vy;
            packet->y0 = packet->y2 = screen_coord;
            screen_coord = screen_points[1].vy;
            packet->y1 = packet->y3 = screen_coord;

            tex_u = (u8)item->tex_u;
            addr_mask = 0xFFFFFF;
            packet->u0 = packet->u1 = tex_u;
            tex_width = (u8)item->size_a;
            tex_u += tex_width;
            packet->u2 = packet->u3 = tex_u;
            tex_v = (u8)item->tex_v;
            /* Compute the byte offset before finishing the texture coordinates. */
            depth_offset = depth_index * sizeof(u32);
            packet->v0 = packet->v2 = tex_v;
            tex_v += (u8)item->size_b;
            color_or_tag_mask = 0xFF000000;
            packet->v1 = packet->v3 = tex_v;

            packet->tag =
                (packet->tag & color_or_tag_mask) |
                ((&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])[depth_offset / sizeof(u32)] & addr_mask);
            (&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])[depth_index] =
                ((&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])[depth_index] & color_or_tag_mask) |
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








/* Moves an animated effect toward the actor's sprite offset and emits randomized fragments until it ends. */
void update_effect_and_spawn_fragments(TargetFragmentEmitterBody *obj)
{
    SVECTOR hit;
    s32 state_count;
    s32 count;
    ObjectNodeHeader *effect;
    FragmentSpawningEffectBody *fragment;
    SpriteFrameState *child;
    void *callback;
    SpriteSourceEntry *resource;
    obj->age++;
    obj->spell->child_active_flags |= 0x8000;
    state_count = -1;

    switch (obj->phase) {
    case 0:
        obj->tpage = GetTPage(0, 1, 0x2C0, 0x100);
        obj->clut = GetClut(0x80, 0x1F7);
        obj->size_b = 0x1F;
        obj->size_a = 0x1F;
        obj->age = 0;
        obj->angle = 0x30;
        obj->phase++;
    /* fallthrough */
    case 1:
        state_count = 14;
        if (resolve_record_orientation_or_fallback(reference_tile_object.source, &reference_tile_object, &hit, 0)) {
            obj->x.v += (hit.vx + view_reference_entity.x.w.i - obj->x.w.i) << 14;
            obj->y.v += (hit.vy + view_reference_entity.y.w.i - obj->y.w.i) << 14;
            obj->z.v += (hit.vz + view_reference_entity.z.w.i - obj->z.w.i) << 14;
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
        if (resolve_record_orientation_or_fallback(reference_tile_object.source, &reference_tile_object, &hit, 0)) {
            obj->x.v += (hit.vx + view_reference_entity.x.w.i - obj->x.w.i) << 15;
            obj->y.v += (hit.vy + view_reference_entity.y.w.i - obj->y.w.i) << 15;
            obj->z.v += (hit.vz + view_reference_entity.z.w.i - obj->z.w.i) << 15;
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
            NODE_MARK_REMOVE(obj);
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

            child->scale_x = child->scale_y = 0x1000;
            child->tpage_abr = 0x60;
            child->frame_entry = resource;
            child->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child->source = resource->source;
            child->frame_index = 0;
            child->frame_ticks = 0;
            child->color.word = 0x00808080;
            fragment->spell = obj->spell;
            fragment->state = 0;
        }
    } while (--count >= 0);
}

/* Marks the referenced object and updates entry and global flags based on target status. */
void mark_referenced_object_and_update_flags(FragmentSpawningEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    TimedTargetHitSpellBody *object;

    object = body->spell;
    object->child_active_flags |= 0x8000;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}


/* Updates an eight-segment effect's samples, motion, color, and lifetime. */
void update_directional_grid_segments(DirectionalGridEffectBody *effect) {
    s32 segment_index;
    s32 base_speed;
    s32 gap_limit;
    for (segment_index = 0; segment_index < 7; segment_index++) {
        effect->entries[segment_index].height = effect->entries[segment_index + 1].height;
    }

    for (segment_index = 7; segment_index >= 0; segment_index--) {
        effect->entries[segment_index].angle += effect->entries[segment_index].angular_velocity;
    }

    effect->stage_ticks--;
    switch (effect->stage) {
    case 0:
        effect->stage_ticks = 0;
        effect->color = 0;
        effect->stage++;
                        /* fallthrough */
    case 1:
    {
        s32 color = effect->color;
        s32 phase = effect->stage_ticks;
        color += 0xC0C0C;
        effect->color = color;
        effect->entries[7].height = rsin(phase << 9) >> 7;
        if (effect->color > 0x60605F) {
            effect->stage_ticks = 0x38;
            effect->stage++;
            return;
        }
        return;
    }
    case 2:
        segment_index = 7;
        base_speed = 0xD0;
        while (segment_index >= 0) {
            s32 index_squared = segment_index * segment_index;
            s32 speed_bias;
            speed_bias = base_speed - (u16)effect->stage_ticks;
            base_speed -= 0x18;
            effect->entries[segment_index].angular_velocity = speed_bias + ((index_squared >> 2) * 0x14);
            segment_index--;
        }
        segment_index = 6;
        gap_limit = 0x160;
        while (segment_index >= 0) {
            s16 next_angle = effect->entries[segment_index + 1].angle;
            s16 angle = effect->entries[segment_index].angle;

            if (gap_limit < next_angle - angle) {
                effect->entries[segment_index].angle = angle + (gap_limit + (gap_limit >> 1));
            }
            gap_limit -= 0x10;
            segment_index--;
        }
        if (effect->stage_ticks < 8) {
            effect->color += (s32)0xFFF3F3F4;
        }
        if (effect->stage_ticks <= 0) {
            effect->stage++;
            return;
        }
        return;
    case 3:
        NODE_MARK_REMOVE(effect);
        return;
    default:
        return;
    }
}
