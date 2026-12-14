#include "shared/audio_commands.h"
/* Targeted attack motion, flickering effect vertices, and jittered triangle trails. */
#include "modules/dungeon_ovl_1840800.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "dungeon/actor.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libc.h"
#include "dungeon/item.h"
#include "dungeon/system.h"

/* The module's entry pointer: the first word of its read-only data, at the row's own address
 * (retail 0x80024000, the row symbol add_flag_adjusted_target_value).  The state table of the switch below follows
 * it at 0x80024008 (gcc's .align 3 for jump tables), and the code starts after the table. */
void (*const dungeon_1840800_entry)(GroundTrailSpell *, ObjectPosition *, SpriteFrameState *) = run_ground_trail_projectile;

/* Moves an attack toward its target, spawns trailing effects, and applies the hit. */
void run_ground_trail_projectile(GroundTrailSpell *spell, ObjectPosition *motion, SpriteFrameState *source_data) {
    GroundTrailSpell *state_obj;
    ObjectNodeHeader *owner;
    SpriteFrameState *source;
    ActorRecord *actor;
    u32 facing;
    ActorRecord *target;
    SpriteFrameState *target_data;
    GroundTrailParticle *effect_data;
    ObjectNodeHeader *effect;
    SpriteFrameState *actor_data;
    s32 step_x;
    s32 step_y;
    s32 offset_x;
    s32 offset_y;
    s32 distance_or_script;
    s32 abs_y;
    s32 dir_offset;
    s32 coord_x;
    s32 velocity_x;
    s32 velocity_y;
    s32 phase;
    s32 start_y;
    s32 end_x;
    s32 coord_y;
    u16 duration;
    state_obj = spell;
    source = source_data;
    actor = state_obj->spell.caster;
    owner = NODE_HEADER(actor);
    facing = (u16)actor->facing;
    coord_x = facing >> 8;
    dir_offset = coord_x & 0xE;
    actor_data = NODE_HEADER(actor)->sprite;
    step_x = dir_step_x[dir_offset >> 1];
    step_y = dir_step_y[dir_offset / 2];
    if (state_obj->spell.phase == 1) {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        coord_x = (s16)sample_terrain_surface_height((u16)motion->x.w.i, (u16)motion->y.w.i,
            (u16)owner->position->z.w.i - 0x30);
        if (coord_x < 0x200) {
            motion->z.w.i = coord_x;
        }
    }
    phase = state_obj->spell.phase;
    state_obj->phase_ticks = (u16) (state_obj->phase_ticks - 1);
    switch (phase) {
    case 0:
    if (!(*state_obj->spell.context & 0x80)) {
        return;
    }
    {
        SpriteFrameState *tile_data;
        s32 search_mode;
        start_y = (s16)get_spell_range(3);
        search_mode = start_y << 0x10;
        tile_data = actor_data;
        end_x = tile_data->tile_x;
        target = scan_actor_along_heading(actor, end_x, tile_data->tile_y,
                                                    actor->facing, search_mode >> 0x10);
    }
    actor->target = target;
    if (target == 0) {
        distance_or_script = 0;
        offset_y = 0;
        offset_x = 0;
        do {
            {
                SpriteFrameState *tile_data = actor_data;
                s32 tile_left;
                s32 tile_left_2;
                s32 tile_top;
                tile_left_2 = (tile_data->tile_x + offset_x) << 6;
                coord_x = tile_left_2 + 0x20;
                tile_top = (tile_data->tile_y + offset_y) << 6;
                coord_y = tile_top + 0x20;
            }
            effect = (ObjectNodeHeader *)(unsigned long)(coord_x & 0xFFFF);
            if ((check_enabled_neighbor_height((u32)effect, (u16)coord_y, (s16)sample_terrain_surface_height((u32)effect, (u16)coord_y, -0x400),
                actor->facing, actor->target) << 0x10) != 0) {
                break;
            }
            distance_or_script += 1;
            offset_y += step_y;
            offset_x += step_x;
        } while (distance_or_script < 2);
        {
            SpriteFrameState *tile_data = actor_data;
            actor->target_tile_x = (u8) (tile_data->tile_x + (step_x * distance_or_script));
            actor->target_tile_y = (u8) (tile_data->tile_y + (step_y * distance_or_script));
        }
    } else {
        target_data = NODE_HEADER(target)->sprite;
        actor->target_tile_x = (u8) target_data->tile_x;
        actor->target_tile_y = (u8) target_data->tile_y;
        if (target_data->flags & 0x8000) {
            if (source->flags & 0x8000) {
                goto start_hit;
            }
        }
    }
    {
        SpriteFrameState *tile_data;

        tile_data = actor_data;
        end_x = actor->target_tile_x;
        abs_y = actor->target_tile_y;
        phase = tile_data->tile_x;
        start_y = tile_data->tile_y;
        coord_x = end_x - phase;
        coord_y = abs_y - start_y;
    }
    distance_or_script = abs(coord_x);
    abs_y = coord_y;
    abs_y = abs(abs_y);
    if (distance_or_script < abs_y) {
        distance_or_script = abs_y;
    }
    state_obj->phase_ticks = (u16) (distance_or_script * 0xC);
    motion->x.v = (s32) (((actor_data->tile_x << 6) + 0x20) << 0x10);
    motion->y.v = (s32) (((actor_data->tile_y << 6) + 0x20) << 0x10);
    motion->velocity_x.v = (s32) ((step_x << 0x16) / 12);
    motion->velocity_y.v = (s32) ((step_y << 0x16) / 12);
    play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
    state_obj->spell.phase = (s16) ((u16) state_obj->spell.phase + 1);
    return;

    case 1:
    case 2:
    motion->velocity_z.v += 0x100;
    coord_y = 0;
    if (actor->target == 0) {
        coord_y = -1;
    }
    coord_x = 2;
    distance_or_script = (s32)&update_flickering_effect_vertices;
next_effect:
    effect = allocate_list_node(0x201, &scene_object_list_anchor.next);
    if (effect != 0) {
        effect->update_callback = (void *)distance_or_script;
        register_node(effect, draw_jittered_triangle_trails);
        duration = state_obj->phase_ticks;
        effect_data = NODE_BODY(effect);
        effect_data->aux = coord_y;
        effect_data->timer = duration;
        effect_data->angle = (s16) (rand() & 0xFFF);
        effect_data->angle2 = (u16) motion->velocity_z.v;
        effect_data->x.v = motion->x.v;
        effect_data->y.v = motion->y.v;
        effect_data->z.v = 0;
        velocity_x = motion->velocity_x.v;
        effect_data->initial_dx = velocity_x;
        effect_data->dx.v = velocity_x;
        velocity_y = motion->velocity_y.v;
        effect_data->initial_dz = 0xFFFD0000;
        effect_data->dz = 0xFFFD0000;
        effect_data->initial_dy = velocity_y;
        effect_data->dy.v = velocity_y;
        effect_data->height = (u16) motion->z.w.i;
        effect_data->parent = state_obj;
        effect_data->state = (s16) ((u16) state_obj->spell.phase - 1);
    }
    coord_x -= 1;
    if (coord_x >= 0) {
        goto next_effect;
    }
    if ((s16) state_obj->phase_ticks > 0) {
        return;
    }
    state_obj->phase_ticks = 5U;
    state_obj->spell.phase = (s16) ((u16) state_obj->spell.phase + 1);
    if (actor->target != 0) {
        return;
    }
start_hit:
    state_obj->spell.phase = 3;
    return;
    case 3:
    if (actor->target != 0) {
        apply_attack_power_and_element_effects(actor->target, 0x10, state_obj->spell.variant, 4, (s32) actor->facing, actor, 2);
    }
    state_obj->phase_ticks = 0x10U;
    state_obj->spell.phase = (s16) ((u16) state_obj->spell.phase + 1);
    return;
    case 4:
    if ((s16) state_obj->phase_ticks > 0) {
        return;
    }
    state_obj->spell.phase = (s16) ((u16) state_obj->spell.phase + 1);
    return;
    case 5:
    if (state_obj->child_flags & 0x8000) {
        state_obj->child_flags = (s16) ((u16) state_obj->child_flags & 0x7FFF);
        return;
    }
    g_dungeon_status.active_actor = 0;
    NODE_HEADER(state_obj)->flags |= NODE_REMOVE;
    object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    return;
    }
}



/* Update a dungeon effect's motion, flickering vertices, and fade state. */
void update_flickering_effect_vertices(GroundTrailParticle *obj)
{
    s32 height_or_index;
    s32 old_timer;
    s32 vertex_extent;
    s32 size_jitter;
    s32 vertex_size;
    s32 size_random;
    s32 query_height;
    s32 z_offset;
    s32 packet_height;
    u8 *vertex_cursor;
    VertexTransformRequest packet;

    obj->parent->child_flags |= 0x8000;
    old_timer = obj->timer--;
    if ((s16)old_timer < 0) {
        obj->state++;
        switch (obj->state) {
        case 1:
            obj->timer = 5;
            if (obj->aux >= 0) {
                break;
            }
            obj->state++;
                                    /* fall through */
        case 2:
            obj->timer = 12;
            obj->dx.v *= 2;
            obj->dy.v *= 2;
            break;
        }
    }

    if (obj->state == 1 && (s16)obj->timer < 5) {
        obj->aux = 1;
        obj->color.c.r += (0xFF - obj->color.c.r) >> 2;
        obj->color.c.g += (0x80 - obj->color.c.g) >> 2;
    } else if (obj->state < 2) {
        height_or_index = (-obj->z.w.i >> 2) + 15;
        if (height_or_index < 16) {
            height_or_index = 16;
        }
        obj->color.c.r = (((rand() & 15) + 0xBE) << 4) / height_or_index;
        obj->color.c.g = (((rand() & 15) + 0x91) << 4) / height_or_index;
        obj->color.c.b = (((rand() & 15) + 10) << 4) / height_or_index;
    }

    obj->angle = (obj->angle + ((rand() & 0xFF)
                  - (obj->z.w.i << 2))) & 0xFFF;

    if (obj->z.v < (s32)0xFFD00000 || obj->state == 3) {
        NODE_HEADER(obj)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

    if (obj->state == 0) {
        obj->x.v += obj->dx.v;
        obj->y.v += obj->dy.v;
    }

    query_height = obj->height;
    query_height -= 0x30;
    query_height = (s16)query_height;
    height_or_index = (s16)sample_terrain_surface_height((u16)obj->x.w.i,
                           (u16)obj->y.w.i, query_height);
    if (height_or_index < 0x200) {
        obj->height = height_or_index;
    }

    if (obj->state < 2) {
        obj->dz += 0x1700;
        obj->z.v += obj->dz;

        height_or_index = -obj->z.w.i;
        size_random = rand();
        vertex_size = (height_or_index >> 1) + ((height_or_index >> 3) * (height_or_index >> 4));
        height_or_index = 3;
        size_random &= 7;
        size_random += 8;
        vertex_extent = vertex_size + size_random;
        obj->vy1 = vertex_extent;
        obj->vx0 = vertex_extent;

        size_random = rand();
        /* Keep the vertex index displacement separate from the height offset. */
        vertex_cursor = (u8 *)obj + 3 * sizeof(DungeonVertex);
        size_jitter = (size_random & 7) + 8;
        vertex_size += size_jitter;
        vertex_size = -vertex_size;
        obj->vy3 = vertex_size;
        obj->vx2 = vertex_size;
        obj->vx3 = 0;
        obj->vy2 = 0;
        obj->vx1 = 0;
        obj->vy0 = 0;
        obj->angle2 += 0x100;

        do {
            ((DungeonVertex *)(vertex_cursor + 0x28))->z = rand() & 15;
            vertex_cursor -= sizeof(DungeonVertex);
        } while (--height_or_index >= 0);

        packet.source = &obj->vx0;
        packet.destination = &obj->vx0;
        packet.rotation.vy = 0;
        packet.rotation.vx = 0;
        packet.rotation.vz = obj->angle;
        packet.translation.vx = obj->x.w.i
        + (rcos((s16)obj->angle2
            + (obj->z.w.i << 4)) >> 8);
        packet.translation.vy = obj->y.w.i
        + (rsin((s16)obj->angle2
            + (obj->z.w.i << 4)) >> 8);
        {
            VertexTransformRequest *packet_ptr = &packet;
            z_offset = (u16)obj->z.w.i;
            packet_height = obj->height + (z_offset << 1);
            packet.translation.vz = packet_height;
            packet.count = 4;
            packet.rotation_mode = 0;
            transform_rotated_vertices(packet_ptr);
        }
        return;
    }

    obj->color.c.r -= obj->color.c.r >> 2;
    obj->color.c.g -= obj->color.c.g >> 2;
    obj->color.c.b -= obj->color.c.b >> 2;
    if ((s16)obj->timer < 10) {
        {
            DungeonFinalView *vertex_view = (DungeonFinalView *)obj;
            height_or_index = 3;
            do {
                vertex_view->block.v[height_or_index].x += obj->dx.w.i;
                vertex_view->block.v[height_or_index].y += obj->dy.w.i;
            } while (--height_or_index >= 0);
        }
    }
}




/* Draw four jittered triangles per linked item into the ordering table. */
s32 draw_jittered_triangle_trails(GroundTrailParticle *first_item)
{
    u16 screen_coords[3];
    GroundTrailParticle *list_item;
    GroundTrailParticle *item_data;
    GameWork *render_context;
    DR_MODE *draw_mode;
    TrailTriangle *triangle;
    u32 depth_index;
    s32 point_index;
    s32 blend_mode;
    s32 byte_offset;
    u32 *ot_entry_base;
    u32 ot_tag;
    ObjectNodeHeader *next;

    list_item = first_item;
    render_context = &g_game_work;

    do {
        item_data = list_item;
        point_index = 3;
        do {
            draw_mode = render_context->draw_buffer->packetCursor;
            render_context->draw_buffer->packetCursor = draw_mode + 1;

            triangle = render_context->draw_buffer->packetCursor;
            render_context->draw_buffer->packetCursor = triangle + 1;

            triangle->color = item_data->color.word;
            SetPolyF3(triangle);
            SetSemiTrans(triangle, 1);

            blend_mode = 3;
            if (item_data->aux > 0) {
                blend_mode = 1;
            }
            SetDrawMode(draw_mode, 0, 0,
                GetTPage(0, blend_mode, 0, 0) & 0xFFFF, 0);

            depth_index = RotTransPers(&((SVECTOR *)&item_data->vx0)[point_index],
                (s32 *)screen_coords, &screen_coords[2], &screen_coords[2]) - 8;

            triangle->x0 = screen_coords[0] + (rand() & 1) + 1;
            triangle->y0 = screen_coords[1] + (rand() & 1) + 1;
            triangle->x1 = screen_coords[0] - (rand() & 1) - 1;
            triangle->y1 = screen_coords[1] + (rand() & 1) + 1;
            triangle->x2 = screen_coords[0] + (rand() & 4) - 2;
            triangle->y2 = screen_coords[1] - (rand() & 1) - 1;

            if (depth_index < 0x1E0U) {
                u32 addr_mask = 0x00FFFFFF;
                u32 length_mask = 0xFF000000;

                byte_offset = depth_index * 4;
                ((GpuLinkTag *)triangle)->addr = ((GpuLinkTag *)&(&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])[depth_index])->addr;
                ot_entry_base = (u32 *)(byte_offset + (long)render_context->draw_buffer);
                ot_tag = ((TrailOrderEntry *)ot_entry_base)->tag;
                (*(u32 *)((u8 *)ot_entry_base + 0xB0)) = (ot_tag & length_mask) |
                    ((u32)triangle & addr_mask);

                draw_mode->tag = (draw_mode->tag & length_mask) |
                    ((&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])[depth_index] & addr_mask);
                (&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])[depth_index] =
                    ((&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])[depth_index] & length_mask) |
                    ((u32)draw_mode & addr_mask);
            }
            point_index--;
        } while (point_index >= 0);

        next = NODE_HEADER(list_item)->chain_next;
        if (next == 0) break;
        list_item = NODE_BODY(next);
    } while (1);

    return 0;
}
