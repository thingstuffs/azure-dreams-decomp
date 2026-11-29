#include "shared/gpu_packets.h"
#include "shared/audio_commands.h"
/* Projectile movement and impact sequencing with projected textured sprite animation. */
#include "modules/dungeon_ovl_1858800.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/effect/particle.h"
#include "dungeon/item.h"
#include "dungeon/system.h"






/* The module's entry pointer: the first word of its read-only data, at the row's own address
 * (retail 0x80024000, the row symbol add_flag_adjusted_target_value).  The state table of the switch below follows
 * it at 0x80024008 (gcc's .align 3 for jump tables), and the code starts after the table. */
void (*const dungeon_1858800_entry)(ProjectileState *, ObjectPosition *, SpriteFrameState *) =
    run_timed_sprite_projectile;

/* Updates a projectile effect, spawning particles and moving toward its target before impact and cleanup. */
void run_timed_sprite_projectile(ProjectileState *effect, ObjectPosition *motion, SpriteFrameState *effect_sprite)
{
    ProjectileActor *caster;
    s32 probe_tile_y;
    ObjectNodeHeader *child;
    s32 sprite_or_x;
    ProjectileParticle *particle_data;
    s32 index_or_x;
    s32 tile_dx;
    s32 tile_dy;
    ProjectileTargetTransform target_pos;
    s16 launch_offset[3];
    ObjectNodeHeader *caster_obj;
    SpriteFrameState *caster_sprite;
    ProjectileActor *target;
    s32 step_x;
    s32 step_y;
    s32 world_x;
    s32 range;
    s32 target_tile;
    s32 abs_dy;
    s32 world_y;
    s32 flags;
    s32 ground_z;
    s32 offset_y;
    s32 distance;
    s32 travel_frames;
    s32 state;

    u8 *direction_x;
    s32 direction_offset;
    caster = effect->caster;
    target = (ProjectileActor *)caster->facing.u;
    caster_obj = NODE_HEADER(caster);
    caster_sprite = NODE_HEADER(caster)->sprite;
    direction_offset = ((u32)target) >> 8;
    direction_offset &= 0xE;
    step_x = dir_step_x[direction_offset >> 1];
    step_y = dir_step_y[direction_offset >> 1];

    if ((u32)(effect->phase.u - 1) < 3) {
        index_or_x = 9;
        do {
            child = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (child != 0) {
                sprite_or_x = (s32)child->sprite;
                child->update_callback = update_timed_sprite_effect;
                child->position->x.v =
                    motion->x.v + (((rand() & 0x3FF) - 511) << 9);
                child->position->y.v =
                    motion->y.v + (((rand() & 0x3FF) - 511) << 9);
                child->position->z.v =
                    motion->z.v + (((rand() & 0x3FF) - 511) << 9);
                if (effect->phase.s == 2) {
                    child->position->velocity_x.v =
                        motion->velocity_x.v >> 2;
                    child->position->velocity_y.v =
                        motion->velocity_y.v >> 2;
                    child->position->x.v +=
                        (step_x << 21) -
                        (((step_x * effect->phase_ticks.s) << 20) / 12);
                    child->position->y.v +=
                        (step_y << 21) -
                        (((step_y * effect->phase_ticks.s) << 20) / 12);
                    particle_data = NODE_BODY(child);
                } else {
                    particle_data = NODE_BODY(child);
                }
                child->position->velocity_z.v = -rand() << 1;
                ((ProjectileSprite *)sprite_or_x)->scale_y = 0x1000;
                ((ProjectileSprite *)sprite_or_x)->scale_x = 0x1000;
                ((ProjectileSprite *)sprite_or_x)->unk_14 |= 0xC;
                if (rand() & 1) {
                    ((ProjectileSprite *)sprite_or_x)->unk_14 |= 1;
                }
                *(s16 *)((u8 *)sprite_or_x + 0x10) = 96;
                ((ProjectileSprite *)sprite_or_x)->frame_entry = &secondary_sprite;
                ((SpriteFrameState *)sprite_or_x)->source = secondary_sprite.source;
                ((ProjectileSprite *)sprite_or_x)->frame_index = 0;
                ((ProjectileSprite *)sprite_or_x)->frame_ticks = 0;
                ((ProjectileSprite *)sprite_or_x)->color.at00u.v = 0x3030C0;
                particle_data->parent = effect;
                particle_data->phase.u = 0;
                particle_data->timer = rand() & 3;
                particle_data->fade_step = index_or_x + 40;
                particle_data->target_tile_x = (s8)caster->target_tile_x.u;
                particle_data->target_tile_y = (s8)caster->target_tile_y.u;
            }
            index_or_x--;
        } while (index_or_x >= 0);
    }

    effect->travel_ticks.u = effect->travel_ticks.u - 1;
    state = effect->phase.s;
    switch (state) {
    case 0:
        if ((((AnimationFlags *)effect->launch_context)->action_state_flags & 0x80) == 0) {
            return;
        }
        if (resolve_record_orientation_or_fallback(caster_obj->sprite->source,
                          caster_obj->sprite, launch_offset, 0) == 0) {
            launch_offset[1] = 0;
            launch_offset[0] = 0;
            launch_offset[2] = (caster_sprite->flags & 0x8000) ? -48 : 0;
        }
        motion->x.v = caster_obj->position->x.v +
                              ((s32)launch_offset[0] << 16);
        motion->y.v = caster_obj->position->y.v +
                              ((s32)launch_offset[1] << 16);
        motion->z.v = caster_obj->position->z.v +
                              ((s32)launch_offset[2] << 16);
        register_node(NODE_HEADER(effect), draw_animated_projectile_quads);
        range = (s16)get_spell_range(7);
        offset_y = caster_sprite->tile_x;
        target = scan_actor_along_heading(caster, offset_y,
                                       caster_sprite->tile_y,
                                       caster->facing.s, range);
        caster->target.p = target;
        if (target == 0) {
            distance = 0;
            tile_dy = distance;
            tile_dx = distance;
            while (distance < get_spell_range(7)) {
                index_or_x = (caster_sprite->tile_x + tile_dx) * 64 + 32;
                offset_y = (caster_sprite->tile_y + tile_dy) * 64 + 32;
                sprite_or_x = index_or_x & 0xFFFF;
                {
                    s32 probe_y;
                    direction_x = (u8 *)(sprite_or_x);
                    probe_y = offset_y & 0xFFFF;
                    ground_z = (s16)sample_terrain_surface_height((s32)direction_x, probe_y,
                                       (s16)(caster_obj->position->z.unsigned_parts.integer - 128));
                }
                probe_tile_y = offset_y & 0xFFFF;
                if ((s16)check_enabled_neighbor_height(sprite_or_x, probe_tile_y, ground_z, caster->facing.s,
                                  caster->target.s) != 0) {
                    break;
                }
                tile_dy += step_y;
                distance++;
                tile_dx += step_x;
            }
            caster->target_tile_x.u = caster_sprite->tile_x + step_x * distance;
            target_tile = caster_sprite->tile_y + step_y * distance;
        } else {
            sprite_or_x = (s32)NODE_HEADER(target)->sprite;
            if ((((ProjectileSprite *)sprite_or_x)->unk_14 & 0x8000) && (effect_sprite->flags & 0x8000)) {
                effect->phase.s = 3;
                return;
            }
            caster->target_tile_x.u = ((ProjectileSprite *)sprite_or_x)->tile_x;
            target_tile = ((ProjectileSprite *)sprite_or_x)->tile_y;
        }
        caster->target_tile_y.u = target_tile;
        target_tile = caster->target_tile_x.s;
        target_pos.x.w.i = (target_tile << 6) + 32;
        target_tile = caster->target_tile_y.s;
        target_pos.y.w.i = (target_tile << 6) + 32;
        target_pos.z.w.i = (s16)sample_terrain_surface_height(target_pos.x.unsigned_parts.integer, target_pos.y.unsigned_parts.integer,
                                           (s16)(caster_obj->position->z.unsigned_parts.integer - 48));
        if (target_pos.z.w.i >= 512) {
            target_pos.z.w.i = caster_obj->position->z.unsigned_parts.integer;
        }
        target_pos.z.w.i -= 48;
        index_or_x = target_pos.x.w.i - motion->x.w.i;
        offset_y = target_pos.y.w.i - motion->y.w.i;
        distance = index_or_x;
        distance = abs(distance);
        abs_dy = offset_y;
        abs_dy = abs(abs_dy);
        if (distance < abs_dy) {
            distance = abs_dy;
        }
        travel_frames = distance / 8;
        travel_frames++;
        effect->travel_ticks.s = travel_frames;
        motion->velocity_x.v = (index_or_x << 16) / effect->travel_ticks.s;
        motion->velocity_y.v = (offset_y << 16) / effect->travel_ticks.s;
        motion->velocity_z.v = (target_pos.z.v - motion->z.v) /
                                 effect->travel_ticks.s;
        effect->phase_ticks.s = 8;
        effect->travel_ticks.u = effect->travel_ticks.u + effect->phase_ticks.u;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        effect->phase.u = effect->phase.u + 1;
        return;

    case 1:
        effect->phase_ticks.s = effect->phase_ticks.s - 1;
        if (effect->phase_ticks.s > 0) {
            return;
        }
        effect->phase_ticks.s = 12;
        effect->phase.u = effect->phase.u + 1;
        return;

    case 2:
        effect->phase_ticks.s = effect->phase_ticks.s - 1;
        if (effect->phase_ticks.s > 0) {
            motion->velocity_x.v += step_x << 16;
            motion->velocity_y.v += step_y << 16;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        world_x = motion->x.w.i;
        if (world_x < 0) {
            world_x += 63;
        }
        if ((world_x >> 6) == (s8)caster->target_tile_x.u) {
            world_y = motion->y.w.i;
            if (world_y < 0) {
                world_y += 63;
            }
            if ((world_y >> 6) == (s8)caster->target_tile_y.u) {
                effect->travel_ticks.u = 0;
            }
        }
        if (effect->travel_ticks.s > 0) {
            return;
        }
        effect->phase.u = effect->phase.u + 1;
        motion->velocity_x.v = step_x << 16;
        motion->velocity_y.v = step_y << 16;
        return;

    case 3:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (caster->target.s != 0) {
            apply_attack_power_and_element_effects(caster->target.p, 10, effect->spell_variant, 1,
                          caster->facing.s, caster, 2);
        }
        effect->travel_ticks.s = 16;
        effect->phase.u = effect->phase.u + 1;
        return;

    case 4:
        unlink_node((u8 *)effect - 0x20);
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        effect->phase.u = effect->phase.u + 1;
        return;

    case 5:
        flags = effect->child_flags;
        if (flags & 0x8000) {
            effect->child_flags = flags & ~0x8000;
            return;
        }
        if (effect->travel_ticks.s > 0) {
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
}
#include "shared/game_work.h"
#include "sdk/libgte_matrix.h"



/* Advance the animation and enqueue a textured quad at the projected position. */
s32 draw_animated_projectile_quads(RenderRecord *render_record, ObjectPosition *position)
{
    SVECTOR world_point;
    s16 screen[4];
    GameWork *render_state = &g_game_work;
    s16 *screen_base = screen;
    s32 half_width;
    s32 *projection_out = &half_width;
    RenderRecord *frame_record;
    u32 depth;
    s32 endpoint;
    s32 height;
    POLY_FT4 *poly;

next_record:
    world_point.vx = (u16)position->x.w.i;
    frame_record = render_record;
    world_point.vy = (u16)position->y.w.i;
    world_point.vz = (u16)position->z.w.i - 14;

    for (endpoint = 0; endpoint < 2; endpoint++) {
        depth = RotTransPers(&world_point, (s32 *)&screen_base[endpoint * 2], projection_out, projection_out) - 8;
        world_point.vz += 28;
    }

    height = screen[1] - screen[3];
    if (++frame_record->frame >= 12) {
        frame_record->frame = 8;
    }

    if (depth < 480) {
        u8 tex_u;
        s32 tex_v;
        s32 ot_offset;

        poly = render_state->draw_buffer->packetCursor;
        render_state->draw_buffer->packetCursor = (u8 *)poly + sizeof(POLY_FT4);
        *(u32 *)&poly->r0 = 0x00808080;
        SetPolyFT4(poly);
        SetSemiTrans(poly, 1);
        poly->tpage = GetTPage(0, 1, 0x2C0, 0x100);
        poly->clut = GetClut(0, 0x1F8);

        half_width = height >> 1;
        poly->x0 = poly->x1 = screen[0] + (u16)half_width;
        poly->x2 = poly->x3 = screen[0] - (u16)half_width;
        poly->y0 = poly->y2 = screen[1];
        poly->y1 = poly->y3 = screen[3];

        tex_u = frame_record->frame;
        ot_offset = depth << 2;
        tex_u = (tex_u & 3) << 5;
        poly->u0 = poly->u1 = tex_u;
        poly->u2 = poly->u3 = tex_u + 31;
        tex_v = ((s16)frame_record->frame >> 2) * 32;
        poly->v0 = poly->v2 = tex_v - 128;
        poly->v1 = poly->v3 = tex_v - 97;

        poly->tag = (poly->tag & 0xFF000000) |
                    (*(u32 *)((u8 *)&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + ot_offset) &
                     0x00FFFFFF);
        *(u32 *)((u8 *)&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + ot_offset) =
            (*(u32 *)((u8 *)&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + ot_offset) & 0xFF000000) |
            ((u32)poly & 0x00FFFFFF);
    }

    position = *(void **)((u8 *)render_record - 8);
    if (position != 0) {
        render_record = (RenderRecord *)((u8 *)position + 0x20);
        position = *(void **)((u8 *)position + 8);
        goto next_record;
    }
    return 0;
}

/* MECHANISM: Separate stack screen/pointer bases force the retail 0x50 frame and s7/s4 roles.
   A 40-byte FT4 plus uncached OT re-addressing restores the body length and reloads.
   The record walk is a loop whose top is the first statement after the prologue (retail
   word 15, the `j 0x80024934` back edge at word 137); the projection loop must index through
   `screen_base`, not through `screen` directly, or gcc materialises the array address again
   (`addiu $s0,$sp,0x18`) where retail copies the base register (`move $s0,$s7`). */
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"



/* Updates effect motion and advances its timed sprite animation. */
void update_timed_sprite_effect(ProjectileParticle *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 state;
    s32 rounded_x;
    s32 rounded_y;
    s32 vel_y;
    s32 vel_z;
    s32 pos_x;
    s32 vel_x;
    void *sprite_word;
    s32 timer_shift;
    u8 red_level;
    s32 timer;
    u16 sprite_scale;
    u8 green_blue;
    ProjectileOwnerFlags *owner;

    pos_x = motion->x.v;
    vel_x = motion->velocity_x.v;
    vel_y = motion->velocity_y.v;
    vel_z = motion->velocity_z.v;
    motion->x.v = pos_x + vel_x;
    motion->y.v = motion->y.v + vel_y;
    motion->z.v = motion->z.v + vel_z;
    owner = effect->parent;
    owner->child_flags = (s32) (owner->child_flags | 0x8000);
    rounded_x = motion->x.w.i;
    if ((rounded_x / 64) == effect->target_tile_x) {
        rounded_y = motion->y.w.i;
        if ((rounded_y / 64) == effect->target_tile_y) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
        }
    }
    state = effect->phase.s;
    timer = effect->timer - 1;
    effect->timer = timer;
    switch (state) {
    case 0:
        timer_shift = timer << 0x10;
        if (timer_shift > 0) {
            return;
        }
        register_node(NODE_HEADER(effect), project_sprite_chain);
        effect->phase.u = effect->phase.u + 1;
        return;
    case 1:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & 0x6000) {
            sprite->unk_04 = 0;
            sprite->frame_ticks = 0;
        }
        if (sprite->color.c.r <= effect->fade_step) {
            motion->velocity_x.v = motion->velocity_x.v * 5;
            motion->velocity_y.v = motion->velocity_y.v * 5;
            motion->velocity_z.v = motion->velocity_z.v * 8;
            sprite->scale_y = 0xC00U;
            sprite->scale_x = 0xC00U;
            sprite->color.word = sprite->color.word * 4;
            if (effect->timer & 1) {
                sprite->frame_entry = shared_sprite_entries;
                sprite_word = shared_sprite_entries[0].source;
            } else {
                sprite->frame_entry = &timed_projectile_sprite_entries;
                sprite_word = timed_projectile_sprite_entries.source;
            }
            sprite->unk_04 = 0;
            sprite->frame_ticks = 0;
            sprite->source = sprite_word;
            effect->phase.u = effect->phase.u + 1;
        } else {
            sprite_scale = sprite->scale_y - 0x200;
            sprite->scale_y = sprite_scale;
            sprite->scale_x = sprite_scale;
            sprite->color.c.r = (u8) (sprite->color.c.r
                - (u8) effect->fade_step);
            green_blue = sprite->color.c.b - ((s32) ((u16) effect->fade_step
                << 0x10) >> 0x12);
            sprite->color.c.b = green_blue;
            sprite->color.c.g = green_blue;
        }
                        /* fall through */
    case 2:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & 0x6000) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        }
        break;
    default:
        return;
    }
}
/* Historic per-row note: The natural 0x20 frame follows from three held arguments and explicit state CFG labels.
   Zero-arg noreturn dispatchers plus a guarded $v0 tail-slot pointer reproduce all five retail tails.
   Volatile ordered initial loads, direct scalar RMWs, and a comparison-local memory fence close scheduling. */
