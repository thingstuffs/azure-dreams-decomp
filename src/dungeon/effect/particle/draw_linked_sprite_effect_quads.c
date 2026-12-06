#include "engine/scene.h"
#include "dungeon/effect/screen.h"
#include "slus.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "shared/object_node_flags.h"
#include "shared/dungeon_sprite_data.h"
/* Linked sprite quad rendering, nearby target effects, and fading radial grids. */
#include "dungeon/effect/particle/draw_linked_sprite_effect_quads.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "modules/dungeon_native_abi.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libc.h"





void update_directional_actor_effect(DirectionalTargetSpell *effect, ObjectPosition *position);

/* The module's entry pointer: the first word of its read-only data, at the row's own address
 * (retail 0x80024000, the row symbol add_flag_adjusted_target_value).  The phase table of the switch below follows
 * it at 0x80024008 (gcc's .align 3 for jump tables), and the code starts after the table. */
void (*const dungeon_19d2800_entry)(DirectionalTargetSpell *, ObjectPosition *) = update_directional_actor_effect;

/* Advances a timed effect, spawns its visuals, and applies it to nearby targets. */
void update_directional_actor_effect(DirectionalTargetSpell *effect, ObjectPosition *position) {
    SVECTOR offset;
    u16 next_phase;
    u16 timer;
    s32 effect_code;
    s16 direction;
    s32 phase_or_delay;
    s32 pos_x;
    s32 pos_y;
    s32 pos_z;
    ActorRecord *target;
    u8 *visual;
    SpriteEffect *sprite_effect;
    RadialGridEffectBody *grid;
    SpriteFrameState *model;
    ActorRecord *actor;
    ObjectNodeHeader *object_data;
    ActorRecord *caster;
    void *location;

    timer = ((volatile DirectionalTargetSpell *) effect)->ticks_left;
    caster = ((volatile DirectionalTargetSpell *) effect)->effect.caster;
    phase_or_delay = effect->effect.phase;
    effect->ticks_left = timer - 1;
    location = NODE_HEADER(caster);
    switch (phase_or_delay) {
    case 0:
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
        position->x.v = ((ObjectNodeHeader *)location)->position->x.v;
        position->y.v = ((ObjectNodeHeader *)location)->position->y.v;
        position->z.v = ((ObjectNodeHeader *)location)->position->z.v;
        effect->effect.phase = effect->effect.phase + 1;
    case 1:
        if (!(*effect->effect.context & 0x80)) {
            return;
        }
        actor = primary_actor_record;
        effect->ticks_left = 0xAU;
        actor->unk_A4.halves.high = actor->unk_A4.halves.high - 1;
        *(u8 *)&actor->unk_A8 = effect->effect.spell_id;
        object_data = allocate_list_node(0x302, &scene_object_list_anchor.next);
        if (object_data != 0) {
            model = ((ObjectNodeHeader *)location)->sprite;
            if (resolve_record_orientation_or_fallback(model->source, model, &offset, 0) == 0) {
                offset.vz = 0;
                offset.vy = 0;
                offset.vx = 0;
            }
            visual = NODE_BODY(object_data);
            sprite_effect = (SpriteEffect *)visual;
            object_data->update_callback = update_animated_target_effect;
            register_node(object_data, draw_linked_sprite_effect_quads);
            pos_x = ((ObjectNodeHeader *)location)->position->x.v + (offset.vx << 0x10);
            position->x.v = pos_x;
            sprite_effect->x.v = pos_x;
            pos_y = ((ObjectNodeHeader *)location)->position->y.v + (offset.vy << 0x10);
            position->y.v = pos_y;
            sprite_effect->y.v = pos_y;
            pos_z = ((ObjectNodeHeader *)location)->position->z.v + (offset.vz << 0x10);
            position->z.v = pos_z;
            sprite_effect->z.v = pos_z;
            sprite_effect->owner = effect;
        }
        next_phase = effect->effect.phase;
        next_phase++;
        effect->effect.phase = next_phase;
        return;
    case 2:
        if ( effect->ticks_left > 0) {
            return;
        }
        if (read_sound_mode_blocking_status(4) != 2) {
            effect_code = 0x300;
        } else {
            effect_code = 0x4300;
        }
        play_sound_if_enabled(effect_code);
        next_phase = effect->effect.phase;
        phase_or_delay = 0xD;
        effect->ticks_left = phase_or_delay;
        next_phase++;
        effect->effect.phase = next_phase;
        return;
    case 3:
        if ( effect->ticks_left == 2) {
            initialize_timed_motion_step(0x18, 0x10);
        }
        if ( effect->ticks_left > 0) {
            return;
        }
        object_data = allocate_list_node(0x302, &scene_object_list_anchor.next);
        if (object_data != 0) {
            visual = NODE_BODY(object_data);
            grid = (RadialGridEffectBody *)visual;
            object_data->update_callback = advance_radial_grid_age_and_expire;
            register_node(object_data, draw_fading_radial_effect_grid);
            direction = (primary_actor_record->facing >> 9) & 7;
            offset.vx = direction;
            grid->origin_x = (s16) (reference_tile_object.tile_position.parts.tile_x + dir_step_x[direction]);
            grid->origin_y = (s16) (reference_tile_object.tile_position.parts.tile_y + dir_step_y[offset.vx]);
            grid->origin_z = position->z.w.i;
            grid->owner = effect;
        }
        next_phase = effect->effect.phase;
        phase_or_delay = 0x10;
        effect->ticks_left = phase_or_delay;
        next_phase++;
        effect->effect.phase = next_phase;
        return;
    case 4:
        if ( effect->ticks_left == 8) {
            ActorRecord *ring_origin = primary_actor_record;
            target = ring_origin;
            if (target != 0) {
                location = &reference_tile_object;
next_target:
                target = find_eligible_nearby_entry(((TileObject *)location)->tile_position.parts.tile_x, ((TileObject *)location)->tile_position.parts.tile_y, ring_origin, target);
                if (target != 0) {
                    if (!(target->flags1C & 0x2000)) {
                        apply_attack_power_and_element_effects(target, 0x10, effect->effect.variant, 0xC, caster->facing,
                            caster, 2);
                    }
                    goto next_target;
                }
            }
        }
        if (!(reference_tile_object.sprite_flags & 0x8000)) {
            if ( effect->ticks_left >= 0) {
                return;
            }
        }
        if (effect->child_flags & 0x8000) {
            effect->child_flags = effect->child_flags & 0x7FFF;
            return;
        }
        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (g_dungeon_status.activity_counts.parts.pending_action_count - 1);
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
}
#include "shared/game_work.h"
#include "shared/gpu_packets.h"


/* The two projected points (centre and one edge): x/y in 4-byte slots. */
typedef struct ScreenPoints {
    u16 x0;
    s16 y0;
    u16 x1;
    s16 y1;
} ScreenPoints;

/* Projects each linked sprite effect and queues a textured quad centred on its screen position into
 * the ordering table.  The chain runs through each header's chain_next link. */
s32 draw_linked_sprite_effect_quads(SpriteEffect *first_item) {
    SVECTOR world_pos;
    ScreenPoints screen_points;
    s32 projection_scratch;
    SpriteEffect *node = first_item;
    GameWork *render_state = &g_game_work;
    void *screen_base = &screen_points;
    ObjectNodeHeader *next_node;

    for (;;) {
        SpriteEffect *item = node;
        void *screen_point;
        s32 point_index;
        u32 depth_index;
        s32 half_width;
        u16 center_z;

        world_pos.vx = item->x.w.i;
        world_pos.vy = item->y.w.i;
        center_z = item->z.w.i;
        world_pos.vz = center_z;
        world_pos.vz = center_z - ((s32)(item->size << 16) >> 17);

        point_index = 0;
        screen_point = screen_base;
        do {
            depth_index = RotTransPers(&world_pos, screen_point, &projection_scratch, &projection_scratch) - 8;
            screen_point = (u8 *)screen_point + 4;
            point_index++;
            world_pos.vz += item->size;
        } while (point_index < 2);

        half_width = (screen_points.y0 - screen_points.y1) >> 1;
        if (depth_index < 0x1E0U) {
            GpuContext *packet_pool;
            POLY_FT4 *packet;
            u8 tex_v;
            u8 tex_u;
            u8 tex_width;
            u16 screen_coord;
            u32 ot_slot;
            u32 depth_offset;
            u32 addr_mask = 0;
            u32 color_or_tag_mask = 0;

            packet_pool = render_state->draw_buffer;
            packet = packet_pool->packetCursor;
            /* The cursor reserves a full textured slot for this quad. */
            packet_pool->packetCursor = (u8 *)packet + 0x34;
            *(u32 *)&packet->r0 = 0xA0A0A0;
            SetPolyFT4(packet);
            SetSemiTrans(packet, 1);

            packet->tpage = item->tpage;
            packet->clut = item->clut;
            screen_coord = screen_points.x0 + half_width;
            packet->x1 = screen_coord;
            packet->x0 = screen_coord;
            screen_coord = screen_points.x0 - half_width;
            packet->x3 = screen_coord;
            packet->x2 = screen_coord;
            screen_coord = screen_points.y0;
            packet->y2 = screen_coord;
            packet->y0 = screen_coord;
            screen_coord = screen_points.y1;
            packet->y3 = screen_coord;
            packet->y1 = screen_coord;

            tex_u = item->tex_u;
            addr_mask = 0xFFFFFF;
            packet->u1 = tex_u;
            packet->u0 = tex_u;
            tex_width = item->tex_width;
            tex_u += tex_width;
            packet->u3 = tex_u;
            packet->u2 = tex_u;
            tex_v = item->tex_v;
            depth_offset = depth_index << 2;
            packet->v2 = tex_v;
            packet->v0 = tex_v;
            tex_v += item->tex_height;
            color_or_tag_mask = 0xFF000000;
            packet->v3 = tex_v;
            packet->v1 = tex_v;

            packet->tag =
                (packet->tag & color_or_tag_mask) |
                (*(u32 *)(depth_offset + (unsigned long)&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE]) & addr_mask);
            ot_slot = depth_offset + (u32)render_state->draw_buffer;
            *(u32 *)((u8 *)ot_slot + 0xB0) =
                (*(u32 *)((u8 *)ot_slot + 0xB0) & color_or_tag_mask) |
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

#ifndef NULL
#define NULL 0
#endif


/* Update the animated effect, track its target, and spawn scattered particles. */
void update_animated_target_effect(SpriteEffect *effect)
{
    SVECTOR target_pos;
    s16 state;
    s32 last_particle;
    s32 particle_index;
    void *display_link;
    u16 frames_left;
    DirectionalTargetSpell *owner;
    void *approach_data;
    SpriteFrameState *approach_target;
    void *follow_data;
    SpriteFrameState *follow_target;
    ObjectNodeHeader *particle;
    AnimatedTargetParticle *particle_state;
    SpriteFrameState *sprite;
    void *particle_data;
    SpriteSourceEntry *display;

    owner = effect->owner;
    effect->age = effect->age + 1;
    owner->child_flags |= 0x8000;
    last_particle = -1;
    state = effect->phase;
    switch (state) {
    case 0:
        effect->tpage = GetTPage(0, 1, 0x2C0, 0x100);
        effect->clut = GetClut(0xC0, 0x1F7);
        effect->tex_height = 0x1F;
        effect->tex_width = 0x1F;
        effect->age = 0;
        effect->size = 0x30;
        effect->phase++;
    case 1:
        last_particle = 0xE;
        approach_data = &reference_tile_object;
        approach_target = approach_data;
        if (resolve_record_orientation_or_fallback(approach_target->source, approach_target, &target_pos, 0) != 0) {
            effect->x.v +=
                ((target_pos.vx + view_reference_entity.x.w.i) -
                 effect->x.w.i) << 14;
            effect->y.v +=
                ((target_pos.vy + view_reference_entity.y.w.i) -
                 effect->y.w.i) << 14;
            effect->z.v +=
                ((target_pos.vz + view_reference_entity.z.w.i) -
                 effect->z.w.i) << 14;
            effect->z.v -=
                rsin((effect->age << 11) / 10) << 9;
        }
        if (effect->age >= 0xA) {
            effect->ticks_left = 0x10;
            effect->phase++;
        }
        break;

    case 2:
        last_particle = 9;
        if (effect->age >= 0xB) {
            last_particle = 4;
        }
        effect->size += 2;
        follow_data = &reference_tile_object;
        follow_target = follow_data;
        if (resolve_record_orientation_or_fallback(follow_target->source, follow_target, &target_pos, 0) != 0) {
            effect->x.v +=
                ((target_pos.vx + view_reference_entity.x.w.i) -
                 effect->x.w.i) << 15;
            effect->y.v +=
                ((target_pos.vy + view_reference_entity.y.w.i) -
                 effect->y.w.i) << 15;
            effect->z.v +=
                ((target_pos.vz + view_reference_entity.z.w.i) -
                 effect->z.w.i) << 15;
        }
        if (effect->age >= 0xD) {
            effect->age = 8;
        }
        frames_left = effect->ticks_left - 1;
        effect->ticks_left = frames_left;
        if (((s32)(frames_left << 16) <= 0) &&
            (effect->age == 0xC)) {
            effect->phase++;
        }
        break;

    case 3:
        last_particle = 5;
        if (effect->age == 0xF) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
    particle_index = last_particle;

    effect->tex_u = ((effect->age & 3) << 5) + 0x80;
    effect->tex_v =
        (((s32)((u16)effect->age << 16) >> 18) << 5) + 0x80;
    if (particle_index >= 0) {
        particle_data = mark_owner_while_sprite_animates;
        display = &secondary_sprite;
        do {
            particle = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (particle != NULL) {
                particle->update_callback = particle_data;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                particle_state = NODE_BODY(particle);
                (particle->position)->x.v =
                    effect->x.v +
                    (((rand() & 0x3FF) - 0x1FF) << 12);
                (particle->position)->y.v =
                    effect->y.v +
                    (((rand() & 0x3FF) - 0x1FF) << 12);
                (particle->position)->z.v =
                    effect->z.v +
                    (((rand() & 0x3FF) - 0x1FF) << 11);
                sprite->scale_y = 0x1000;
                sprite->scale_x = 0x1000;
                sprite->tpage_abr = 0x60;
                sprite->frame_entry = display;
                sprite->flags |= 0xC;
                display_link = display->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = 0x808080;
                sprite->source = display_link;
                particle_state->owner = effect->owner;
                particle_state->unk_4C = 0;
            }
            particle_index -= 1;
        } while (particle_index >= 0);
    }
}


/* Marks the owner and removes the sprite after its animation completes. */
void mark_owner_while_sprite_animates(AnimatedTargetParticle *effect, ObjectPosition *unused, SpriteFrameState *sprite) {
    DirectionalTargetSpell *owner = effect->owner;

    owner->child_flags |= 0x8000;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & 0x6000) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
#include "m2c_compat.h"




/* Initialize object coordinates and set completion flags after 32 ticks. */
void advance_radial_grid_age_and_expire(RadialGridEffectBody *object) {
    s32 tile_x;
    s32 tile_y;
    s32 offset_tile_x;
    s32 offset_tile_y;

    object->owner->child_flags |= 0x8000;
    object->age = object->age + 1;
    if (object->initialized != 0) {
        if (object->initialized != 1) {
            return;
        }
    } else {
        tile_x = object->origin_x;
        tile_y = object->origin_y;
        object->age = 0U;
        object->center_x = (s16) ((tile_x << 6) + 0x20);
        object->center_y = (s16) ((tile_y << 6) + 0x20);
        offset_tile_x = object->origin_x;
        offset_tile_y = object->origin_y;
        object->origin_x = (s16) ((offset_tile_x - 7) << 6);
        object->origin_y = (s16) ((offset_tile_y - 7) << 6);
        object->initialized = object->initialized + 1;
    }
    if (object->age >= 0x20) {
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        (object_flag_block.flags) = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}


/* Draw fading radial grids of shaded quads for the linked effects. */
s32 draw_fading_radial_effect_grid(RadialGridEffectBody *effect_data) {
    u16 vertex[4];
    u32 screen_grid[16][16];
    s32 depth_cue;
    s32 projection_flags;
    RadialGridEffectBody *effect;
    ObjectNodeHeader *next_node;
    GameWork *gw = &g_game_work;
    u8 *scratch = (u8 *)0x1f800000;
    s32 grid_last = 15;

    do {
        effect = effect_data;

        {
            s32 seed_index = 7;
            u32 *seed_color;
            seed_color = (u32 *)scratch + 7;
            seed_loop: {
                s32 phase;
                s32 shade;
                s32 upper_channels;
                phase = seed_index + effect->age;
                shade = rsin(phase * 1200);
                shade = (shade >> 7) + 32;
                upper_channels = (shade << 8) + (shade << 16);
                shade += upper_channels;
                *seed_color = shade;
                seed_color--;
            } if (--seed_index >= 0) goto seed_loop;
        }

        {
            s32 row;
            for (row = 0; row < 16; row++) {
                s32 row_offset;
                s32 column;
                column = 0;
                row_offset = row << 6;
                do {
                    s32 dx_square;
                    s32 dy_square;
                    s32 distance;
                    s32 shade;
                    s32 faded_shade;
                    s32 column_offset = column << 6;

                    vertex[0] = effect->origin_x + column_offset;
                    vertex[1] = effect->origin_y + row_offset;
                    vertex[2] = effect->origin_z;
                    RotTransPers(vertex, &screen_grid[column][row],
                        &depth_cue, &projection_flags);

                    vertex[0] -= effect->center_x;
                    dx_square = (s16)vertex[0] * (s16)vertex[0];
                    vertex[1] -= effect->center_y;
                    dy_square = (s16)vertex[1] * (s16)vertex[1];
                    distance = SquareRoot0(dx_square + dy_square);
                    shade = rsin(
                        100 * (distance >> 2) -
                        (effect->age << 8));
                    shade = (shade >> 7) + 32;
                    faded_shade = shade * (32 - effect->age);
                    depth_cue = shade;
                    if (faded_shade < 0) {
                        faded_shade += 31;
                    }
                    {
                        u8 *color_column;
                        color_column = (u8 *)(column << 2);
                        column++;
                        faded_shade >>= 5;
                        color_column = (u8 *)((u32)color_column + (u32)scratch);
                        depth_cue = faded_shade;
                        *(u32 *)(row_offset + (unsigned long)color_column) =
                            faded_shade + (faded_shade << 8) + (faded_shade << 16);
                    }
                } while (column < 16);
            }
        }

        {
            s32 age = effect->age;
            s32 first_cell;
            s32 row;
            s32 row_limit;

            if (age < 7) {
                first_cell = 7 - age;
            } else {
                first_cell = 0;
            }
            row = first_cell;
            row_limit = grid_last - row;

            if (row < row_limit) {
                s32 saved_row_limit = row_limit;
                s32 draw_row = 1;
                do {
                    s32 column;
                    column = first_cell;
                    if (draw_row) {
                        s32 row_offset = row << 6;
                        s32 column_limit;
                        u8 *color_column;

                        do {
                            POLY_G4 *quad;
                            u32 *vertex_colors;
                            color_column = (u8 *)((column << 2) + (unsigned long)scratch);

                            {
                                GpuContext *packet_pool;
                                packet_pool = gw->draw_buffer;
                                quad = packet_pool->packetCursor;
                                packet_pool->packetCursor = quad + 1;
                            }

                            vertex_colors = (u32 *)(row_offset + (unsigned long)color_column);
                            /* Each color and each projected point occupies one command word. */
                            *(u32 *)&quad->red0 = vertex_colors[0];
                            *(u32 *)&quad->red1 = vertex_colors[16];
                            *(u32 *)&quad->red2 = vertex_colors[1];
                            *(u32 *)&quad->red3 = vertex_colors[17];
                            SetPolyG4(quad);
                            SetSemiTrans(quad, 1);

                            *(u32 *)&quad->x0 = screen_grid[column][row];
                            *(u32 *)&quad->x1 = screen_grid[column][row + 1];
                            *(u32 *)&quad->x2 = screen_grid[column + 1][row];
                            *(u32 *)&quad->x3 = screen_grid[column + 1][row + 1];
                            column++;
                            {
                                s32 last_vertex = 15;
                                column_limit = last_vertex - first_cell;
                            }

                            ((GpuLinkTag *)quad)->addr = ((GpuLinkTag *)&gw->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])->addr;
                            ((GpuLinkTag *)&gw->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])->addr = (u32)quad;
                        } while (column < column_limit);
                    }
                    row++;
                } while (row < saved_row_limit);
            }
        }

        {
            DR_MODE *draw_mode;
            s32 texture_page;

            {
                GpuContext *packet_pool;
                packet_pool = gw->draw_buffer;
                draw_mode = packet_pool->packetCursor;
                packet_pool->packetCursor = draw_mode + 1;
            }
            texture_page = func_80066460(0, 2, 0, 0);
            SetDrawMode(draw_mode, 0, 0, texture_page & 0xffff, 0);

            ((GpuLinkTag *)&draw_mode->tag)->addr = ((GpuLinkTag *)&gw->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])->addr;
            ((GpuLinkTag *)&gw->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE])->addr = (u32)draw_mode;
        }

        next_node = NODE_HEADER(effect_data)->chain_next;
        if (next_node == 0) break;
        effect_data = NODE_BODY(next_node);
    } while (1);

    return 0;
}
