#include "engine/scene.h"
#include "dungeon/effect/screen.h"
#include "slus.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "shared/vector.h"
#include "shared/object_node_flags.h"
#include "shared/dungeon_sprite_data.h"
/* Linked sprite quad rendering, nearby target effects, and fading radial grids. */
#include "shared/actor_status_flags.h"
#include "shared/object_flags.h"
#include "dungeon/effect/particle/draw_linked_sprite_effect_quads.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "modules/dungeon_native_abi.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libc.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/entity_objects.h"
#include "shared/audio_commands.h"
#include "shared/slus_callbacks.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/effect/projected_quad_scratch.h"


/* The module's entry pointer, the first word of its read-only data. The phase table of the switch below
 * follows it, and then the code. */
void (*const dungeon_19d2800_entry)(TimedTargetHitSpellBody *, ObjectPosition *) = update_earth_shaker_spell;

/* SpellEffectHeader.phase of update_radial_grid_area_strike_spell. */
enum GridStrikePhase {
    GRID_STRIKE_BEGIN = 0,
    GRID_STRIKE_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the sprite at the caster */
    GRID_STRIKE_START_SOUND = 2, /* ten ticks later */
    GRID_STRIKE_CREATE_GRID = 3, /* after 13 ticks, on the tile ahead of the player */
    GRID_STRIKE_HIT = 4, /* hit the actors near the player when eight ticks are left, then wait until no part is left */
};

/* Advances a timed effect, spawns its visuals, and applies it to nearby targets. */
void update_earth_shaker_spell(TimedTargetHitSpellBody *effect, ObjectPosition *position) {
    SVECTOR offset;
    s32 effect_code;
    s16 direction;
    ActorRecord *target;
    void *visual;
    TargetFragmentEmitterBody *sprite_effect;
    RadialGridEffectBody *grid;
    SpriteFrameState *model;
    ActorRecord *actor;
    ObjectNodeHeader *object_data;
    ActorRecord *caster;
    ObjectNodeHeader *location;

    caster = effect->spell.caster;
    location = NODE_HEADER(caster);
    effect->ticks_left--;
    switch (effect->spell.phase) {
    case GRID_STRIKE_BEGIN:
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
        position->x.v = location->position->x.v;
        position->y.v = location->position->y.v;
        position->z.v = location->position->z.v;
        effect->spell.phase++;
    /* fallthrough */
    case GRID_STRIKE_WAIT_RELEASE:
        if (!(*effect->spell.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        actor = primary_actor_record;
        effect->ticks_left = 0xA;
        actor->action_data.halves.high--;
        actor->tail.player.attack_spell_id = effect->spell.spell_id;
        object_data = allocate_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (object_data != 0) {
            model = location->sprite;
            if (get_sprite_attachment_offset(model->source, model, &offset, 0) == 0) {
                offset.vx = offset.vy = offset.vz = 0;
            }
            visual = NODE_BODY(object_data);
            sprite_effect = visual;
            object_data->update_callback = update_player_fragment_emitter;
            register_node(object_data, draw_linked_sprite_effect_quads);
            sprite_effect->x.v = position->x.v = location->position->x.v + (offset.vx << 0x10);
            sprite_effect->y.v = position->y.v = location->position->y.v + (offset.vy << 0x10);
            sprite_effect->z.v = position->z.v = location->position->z.v + (offset.vz << 0x10);
            sprite_effect->spell = effect;
        }
        effect->spell.phase++;
        return;
    case GRID_STRIKE_START_SOUND:
        if (effect->ticks_left > 0) {
            return;
        }
        if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
            effect_code = AUDIO_PLAY_CD_CUE;
        } else {
            effect_code = AUDIO_RESUME_CD;
        }
        play_sound_if_enabled(effect_code);
        effect->ticks_left = 0xD;
        effect->spell.phase++;
        return;
    case GRID_STRIKE_CREATE_GRID:
        if (effect->ticks_left == 2) {
            start_camera_shake(0x18, 0x10);
        }
        if (effect->ticks_left > 0) {
            return;
        }
        object_data = allocate_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (object_data != 0) {
            visual = NODE_BODY(object_data);
            grid = visual;
            object_data->update_callback = advance_radial_grid_age_and_expire;
            register_node(object_data, draw_fading_radial_effect_grid);
            direction = FACING_DIRECTION(primary_actor_record->creature.facing);
            offset.vx = direction;
            grid->origin_x = reference_tile_object.tile_x + dir_step_x[direction];
            grid->origin_y = reference_tile_object.tile_y + dir_step_y[offset.vx];
            grid->origin_z = position->z.w.i;
            grid->owner = effect;
        }
        effect->ticks_left = 0x10;
        effect->spell.phase++;
        return;
    case GRID_STRIKE_HIT:
        if (effect->ticks_left == 8) {
            ActorRecord *ring_origin = primary_actor_record;
            target = ring_origin;
            while (target != 0) {
                target = find_next_actor_in_room_or_adjacent(reference_tile_object.tile_x, reference_tile_object.tile_y, ring_origin, target);
                if (target != 0) {
                    if (!(target->creature.state_flags & ACTOR_PLAYER_SIDE)) {
                        apply_attack_power_and_element_effects(target, 0x10, effect->spell.variant, ACTOR_ELEMENT_WIND | HIT_NOT_REFLECTED, caster->creature.facing,
                            caster, 2);
                    }
                }
            }
        }
        if (!(reference_tile_object.flags & SPRITE_OFFSCREEN)) {
            if (effect->ticks_left >= 0) {
                return;
            }
        }
        if (effect->child_active_flags & SPELL_PART_ALIVE) {
            effect->child_active_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(effect);
        return;
    }
}


/* Projects each linked sprite effect and queues a textured quad centred on its screen position into
 * the ordering table.  The chain runs through each header's chain_next link. */
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *node, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    SVECTOR world_pos;
    DVECTOR screen_points[2];
    s32 projection_scratch;
    GameWork *render_state = &g_game_work;
    ObjectNodeHeader *next_node;

    for (;;) {
        TargetFragmentEmitterBody *item = node;
        s32 i;
        u32 depth;
        s32 half_width;
        POLY_FT4 *packet;
        POLY_GT4 *reservation;
        u8 tex_u;
        u8 tex_v;

        world_pos.vx = item->x.w.i;
        world_pos.vy = item->y.w.i;
        world_pos.vz = item->z.w.i;
        world_pos.vz -= item->size >> 1;
        for (i = 0; i < 2; i++) {
            depth = RotTransPers(&world_pos, (s32 *)&screen_points[i], &projection_scratch, &projection_scratch) - 8;
            world_pos.vz += item->size;
        }

        half_width = (screen_points[0].vy - screen_points[1].vy) >> 1;
        if (depth < GPU_ORDER_DEPTH_COUNT) {
            packet = render_state->draw_buffer->packetCursor;
            /* The cursor reserves a full textured slot for this quad. */
            reservation = render_state->draw_buffer->packetCursor;
            render_state->draw_buffer->packetCursor = reservation + 1;
            /* BYTES: writes the packed color and command together. */
            *(u32 *)&packet->r0 = 0xA0A0A0;
            SetPolyFT4(packet);
            SetSemiTrans(packet, 1);
            packet->tpage = item->tpage;
            packet->clut = item->clut;
            packet->x0 = packet->x1 = screen_points[0].vx + half_width;
            packet->x2 = packet->x3 = screen_points[0].vx - half_width;
            packet->y0 = packet->y2 = screen_points[0].vy;
            packet->y1 = packet->y3 = screen_points[1].vy;
            tex_u = item->tex_u;
            packet->u0 = packet->u1 = tex_u;
            tex_u += item->tex_width;
            packet->u2 = packet->u3 = tex_u;
            tex_v = item->tex_v;
            packet->v0 = packet->v2 = tex_v;
            tex_v += item->tex_height;
            packet->v1 = packet->v3 = tex_v;
            addPrim(&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], packet);
        }

        next_node = NODE_HEADER(node)->chain_next;
        if (next_node == 0) {
            break;
        }
        node = NODE_BODY(next_node);
    }

    return 0;
}



/* Update the animated effect, track its target, and spawn scattered particles. */
void update_player_fragment_emitter(TargetFragmentEmitterBody *effect)
{
    SVECTOR target_pos;
    s32 last_particle;
    s32 particle_index;
    void *display_link;
    TimedTargetHitSpellBody *owner;
    void *approach_data;
    SpriteFrameState *approach_target;
    void *follow_data;
    SpriteFrameState *follow_target;
    ObjectNodeHeader *particle;
    FragmentSpawningEffectBody *particle_state;
    SpriteFrameState *sprite;
    void *particle_data;
    SpriteSourceEntry *display;

    owner = effect->spell;
    effect->frame++;
    owner->child_active_flags |= SPELL_PART_ALIVE;
    last_particle = -1;
    switch (effect->phase) {
    case 0:
        effect->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x2C0, 0x100);
        effect->clut = GetClut(0xC0, 0x1F7);
        effect->tex_width = effect->tex_height = 0x1F;
        effect->frame = 0;
        effect->size = 0x30;
        effect->phase++;
    /* fallthrough */
    case 1:
        last_particle = 0xE;
        approach_data = &reference_tile_object;
        approach_target = approach_data;
        if (get_sprite_attachment_offset(approach_target->source, approach_target, &target_pos, 0) != 0) {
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
                rsin((effect->frame << 11) / 10) << 9;
        }
        if (effect->frame >= 0xA) {
            effect->timer = 0x10;
            effect->phase++;
        }
        break;

    case 2:
        last_particle = 9;
        if (effect->frame >= 0xB) {
            last_particle = 4;
        }
        effect->size += 2;
        follow_data = &reference_tile_object;
        follow_target = follow_data;
        if (get_sprite_attachment_offset(follow_target->source, follow_target, &target_pos, 0) != 0) {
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
        if (effect->frame >= 0xD) {
            effect->frame = 8;
        }
        effect->timer--;
        if ((effect->timer <= 0) &&
            (effect->frame == 0xC)) {
            effect->phase++;
        }
        break;

    case 3:
        last_particle = 5;
        if (effect->frame == 0xF) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    particle_index = last_particle;

    effect->tex_u = ((effect->frame & 3) << 5) + 0x80;
    effect->tex_v =
        ((effect->frame >> 2) << 5) + 0x80;
    if (particle_index >= 0) {
        particle_data = mark_owner_while_sprite_animates;
        display = &secondary_sprite;
        do {
            particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != NULL) {
                particle->update_callback = particle_data;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                particle_state = NODE_BODY(particle);
                particle->position->x.v =
                    effect->x.v +
                    (((rand() & 0x3FF) - 0x1FF) << 12);
                particle->position->y.v =
                    effect->y.v +
                    (((rand() & 0x3FF) - 0x1FF) << 12);
                particle->position->z.v =
                    effect->z.v +
                    (((rand() & 0x3FF) - 0x1FF) << 11);
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->frame_entry = display;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                display_link = display->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = COLOR_NEUTRAL;
                sprite->source = display_link;
                particle_state->spell = effect->spell;
                particle_state->state = 0;
            }
            particle_index -= 1;
        } while (particle_index >= 0);
    }
}


/* Marks the owner and removes the sprite after its animation completes. */
void mark_owner_while_sprite_animates(FragmentSpawningEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    TimedTargetHitSpellBody *owner = effect->spell;

    owner->child_active_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(effect);
    }
}




/* Ages the grid of an area strike spell: sets its center and corner on the first update and removes it 32 updates
 * later. */
void advance_radial_grid_age_and_expire(RadialGridEffectBody *body) {
    s32 tile_x;
    s32 tile_y;
    s32 offset_tile_x;
    s32 offset_tile_y;

    body->owner->child_active_flags |= SPELL_PART_ALIVE;
    body->age++;
    if (body->initialized != 0) {
        if (body->initialized != 1) {
            return;
        }
    } else {
        tile_x = body->origin_x;
        tile_y = body->origin_y;
        body->age = 0;
        body->center_x = tile_center(tile_x);
        body->center_y = tile_center(tile_y);
        offset_tile_x = body->origin_x;
        offset_tile_y = body->origin_y;
        body->origin_x = (offset_tile_x - 7) << 6;
        body->origin_y = (offset_tile_y - 7) << 6;
        body->initialized++;
    }
    if (body->age >= 0x20) {
        NODE_MARK_REMOVE(body);
    }
}


/* Draw fading radial grids of shaded quads for the linked effects. */
s32 draw_fading_radial_effect_grid(RadialGridEffectBody *effect_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    SVECTOR vertex;
    s32 screen_grid[16][16];
    s32 depth_cue;
    s32 projection_flags;
    RadialGridEffectBody *effect;
    ObjectNodeHeader *next_node;
    GameWork *gw = &g_game_work;
    /* The scratchpad holds one packed shade for each of the 16 by 16 vertices. */
    u32 *shades = (u32 *)0x1F800000;
    s32 grid_last = 15;

    do {
        s32 shade_2;
        s32 upper_channels;
        s32 seed_index;
        u32 *seed_color;
        s32 row;
        s32 age;
        s32 first_cell;
        s32 row_limit;
        DR_MODE *draw_mode;

        effect = effect_data;

        seed_index = 7;
        seed_color = &shades[7];
        seed_loop:
        shade_2 = rsin((seed_index + effect->age) * 1200);
        shade_2 = (shade_2 >> 7) + 32;
        upper_channels = (shade_2 << 8) + (shade_2 << 16);
        shade_2 += upper_channels;
        *seed_color = shade_2;
        seed_color--;
        if (--seed_index >= 0) goto seed_loop;

        for (row = 0; row < 16; row++) {
            s32 column;
            for (column = 0; column < 16; column++) {
                s32 distance;
                s32 shade;
                s32 column_offset = column << 6;

                vertex.vx = effect->origin_x + column_offset;
                vertex.vy = effect->origin_y + row * 64;
                vertex.vz = effect->origin_z;
                RotTransPers(&vertex, &screen_grid[column][row],
                    &depth_cue, &projection_flags);

                vertex.vx -= effect->center_x;
                vertex.vy -= effect->center_y;
                distance = SquareRoot0(vertex.vx * vertex.vx + vertex.vy * vertex.vy);
                shade = rsin(
                    100 * (distance >> 2) -
                    (effect->age << 8));
                depth_cue = (shade >> 7) + 32;
                depth_cue = depth_cue * (32 - effect->age) / 32;
                (shades + column)[row * 16] = depth_cue + (depth_cue << 8) + (depth_cue << 16);
            }
        }

        age = effect->age;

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
                    s32 column_limit;

                    do {
                        GpuContext *quad_buffer;
                        s32 last_vertex;
                        ProjectedShadedQuad *quad;
                        quad_buffer = gw->draw_buffer;
                        quad = quad_buffer->packetCursor;
                        quad_buffer->packetCursor = quad + 1;

                        quad->color0.word = (shades + column)[row * 16];
                        quad->color1.word = (shades + column)[row * 16 + 16];
                        quad->color2.word = (shades + column)[row * 16 + 1];
                        quad->color3.word = (shades + column)[row * 16 + 17];
                        SetPolyG4((POLY_G4 *)quad);
                        SetSemiTrans(quad, 1);

                        quad->xy0.word = screen_grid[column][row];
                        quad->xy1.word = screen_grid[column][row + 1];
                        quad->xy2.word = screen_grid[column + 1][row];
                        quad->xy3.word = screen_grid[column + 1][row + 1];
                        column++;
                        last_vertex = 15;
                        column_limit = last_vertex - first_cell;

                        addPrim(&gw->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], quad);
                    } while (column < column_limit);
                }
                row++;
            } while (row < saved_row_limit);
        }

        draw_mode = gw->draw_buffer->packetCursor;
        gw->draw_buffer->packetCursor = draw_mode + 1;
        SetDrawMode(draw_mode, 0, 0, GetTPage(0, 2, 0, 0) & 0xFFFF, 0);
        addPrim(&gw->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], draw_mode);

        next_node = NODE_HEADER(effect_data)->chain_next;
        if (next_node == 0) break;
        effect_data = NODE_BODY(next_node);
    } while (1);

    return 0;
}
