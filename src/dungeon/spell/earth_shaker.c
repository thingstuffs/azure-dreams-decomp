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
#include "dungeon/spell/earth_shaker.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_packet.h"
#include "dungeon/effect/sprite/offset_parent.h"
#include "sdk/libc.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/entity_objects.h"
#include "shared/audio_commands.h"
#include "shared/slus_callbacks.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect.h"
#include "dungeon/effect/particle.h"

/* The module's entry pointer, the first word of its read-only data. The phase table of the switch below
 * follows it, and then the code. */
void (*const earth_shaker_entry)(TimedSpellBody *, ObjectPosition *) = update_earth_shaker_spell;

/* SpellEffectHeader.phase of update_earth_shaker_spell. */
enum GridStrikePhase {
    GRID_STRIKE_BEGIN = 0,
    GRID_STRIKE_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the sprite at the caster */
    GRID_STRIKE_START_SOUND = 2, /* ten ticks later */
    GRID_STRIKE_CREATE_GRID = 3, /* after 13 ticks, on the tile ahead of the player */
    GRID_STRIKE_HIT = 4, /* hit the actors near the player when eight ticks are left, then wait until no part is left */
};

/* Runs the player's area strike spell: shows its effects, then strikes the opponents in the player's room or next to
 * the player. */
void update_earth_shaker_spell(TimedSpellBody *effect, ObjectPosition *position) {
    SVECTOR offset;
    s32 audio_command;
    s16 direction;
    ActorRecord *target;
    void *emitter_or_grid;
    TargetFragmentEmitterBody *sprite_effect;
    RadialGridEffectBody *grid;
    SpriteFrameState *caster_sprite;
    ActorRecord *actor;
    ObjectNodeHeader *part_node;
    ActorRecord *caster;
    ObjectNodeHeader *caster_node;

    caster = effect->effect.caster;
    caster_node = NODE_HEADER(caster);
    effect->ticks_left--;
    switch (effect->effect.phase) {
    case GRID_STRIKE_BEGIN:
        ((PlayerRecord *)primary_actor_record)->special_attack = PLAYER_ATTACK_SKIP_NORMAL;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = NULL;
        position->x.v = caster_node->position->x.v;
        position->y.v = caster_node->position->y.v;
        position->z.v = caster_node->position->z.v;
        effect->effect.phase++;
    /* fallthrough */
    case GRID_STRIKE_WAIT_RELEASE:
        if (!(*effect->effect.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        actor = primary_actor_record;
        effect->ticks_left = 10;
        actor->action_data.halves.high--;
        actor->tail.player.attack_spell_id = effect->effect.spell_id;
        part_node = alloc_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (part_node != NULL) {
            caster_sprite = caster_node->sprite;
            if (get_sprite_attachment_offset(caster_sprite->source, caster_sprite, &offset, 0) == NULL) {
                offset.vx = offset.vy = offset.vz = 0;
            }
            emitter_or_grid = NODE_BODY(part_node);
            sprite_effect = emitter_or_grid;
            part_node->update_callback = update_player_fragment_emitter;
            register_node(part_node, draw_linked_sprite_effect_quads);
            sprite_effect->x.v = position->x.v = caster_node->position->x.v + (offset.vx << 16);
            sprite_effect->y.v = position->y.v = caster_node->position->y.v + (offset.vy << 16);
            sprite_effect->z.v = position->z.v = caster_node->position->z.v + (offset.vz << 16);
            sprite_effect->spell = effect;
        }
        effect->effect.phase++;
        return;
    case GRID_STRIKE_START_SOUND:
        if (effect->ticks_left > 0) {
            return;
        }
        if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
            audio_command = AUDIO_PLAY_CD_CUE;
        } else {
            audio_command = AUDIO_RESUME_CD;
        }
        play_sound_if_enabled(audio_command);
        effect->ticks_left = 13;
        effect->effect.phase++;
        return;
    case GRID_STRIKE_CREATE_GRID:
        if (effect->ticks_left == 2) {
            start_camera_shake(24, 0x10);
        }
        if (effect->ticks_left > 0) {
            return;
        }
        part_node = alloc_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (part_node != NULL) {
            emitter_or_grid = NODE_BODY(part_node);
            grid = emitter_or_grid;
            part_node->update_callback = update_radial_grid_age;
            register_node(part_node, draw_fading_radial_effect_grid);
            direction = FACING_DIRECTION(primary_actor_record->creature.facing);
            offset.vx = direction;
            grid->origin_x = reference_tile_object.tile_x + dir_step_x[direction];
            grid->origin_y = reference_tile_object.tile_y + dir_step_y[offset.vx];
            grid->origin_z = position->z.w.i;
            grid->owner = effect;
        }
        effect->ticks_left = 16;
        effect->effect.phase++;
        return;
    case GRID_STRIKE_HIT:
        if (effect->ticks_left == 8) {
            ActorRecord *ring_origin = primary_actor_record;
            target = ring_origin;
            while (target != NULL) {
                target = find_next_actor_in_room_or_adjacent(reference_tile_object.tile_x, reference_tile_object.tile_y,
                                                             ring_origin, target);
                if (target != NULL) {
                    if (!(target->creature.state_flags & ACTOR_PLAYER_SIDE)) {
                        apply_attack_power_and_element_effects(target, 0x10, effect->effect.variant,
                                                               ACTOR_ELEMENT_WIND | HIT_NOT_REFLECTED,
                                                               caster->creature.facing, caster, 2);
                    }
                }
            }
        }
        if (!(reference_tile_object.flags & SPRITE_OFFSCREEN)) {
            if (effect->ticks_left >= 0) {
                return;
            }
        }
        if (effect->particle_flags & SPELL_PART_ALIVE) {
            effect->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = NULL;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(effect);
        return;
    }
}

/* Projects each linked sprite effect and queues a textured quad centred on its screen position into
 * the ordering table.  The chain runs through each header's chain_next link. */
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *node, ObjectPosition *unused_position,
                                    SpriteFrameState *unused_sprite) {
    SVECTOR world_pos;
    PackedScreenPoint screen_points[2];
    s32 projection_scratch;
    GameWork *render_state = &g_game_work;
    ObjectNodeHeader *next_node;

    for (;;) {
        TargetFragmentEmitterBody *emitter = node;
        s32 i;
        u32 depth;
        s32 half_width;
        SpriteQuadPacket *packet;
        VerticalQuadSlot *reservation;
        u8 tex_u;
        u8 tex_v;

        world_pos.vx = emitter->x.w.i;
        world_pos.vy = emitter->y.w.i;
        world_pos.vz = emitter->z.w.i;
        world_pos.vz -= emitter->size >> 1;
        for (i = 0; i < 2; i++) {
            depth = RotTransPers(&world_pos, &screen_points[i].word, &projection_scratch, &projection_scratch) - 8;
            world_pos.vz += emitter->size;
        }

        half_width = (screen_points[0].parts.y - screen_points[1].parts.y) >> 1;
        if (depth < GPU_ORDER_DEPTH_COUNT) {
            packet = render_state->draw_buffer->packetCursor;
            /* Reserves a POLY_GT4 sized slot, though the quad written is a POLY_FT4. */
            reservation = render_state->draw_buffer->packetCursor;
            render_state->draw_buffer->packetCursor = reservation + 1;
            packet->color.word = FRAGMENT_QUAD_RGB;
            SetPolyFT4(&reservation->quad);
            SetSemiTrans(&reservation->quad, GPU_SEMITRANS_ON);
            packet->tex1.halves.attr = emitter->tpage;
            packet->tex0.halves.attr = emitter->clut;
            packet->xy0.parts.x = packet->xy1.parts.x = screen_points[0].parts.x + half_width;
            packet->xy2.parts.x = packet->xy3.parts.x = screen_points[0].parts.x - half_width;
            packet->xy0.parts.y = packet->xy2.parts.y = screen_points[0].parts.y;
            packet->xy1.parts.y = packet->xy3.parts.y = screen_points[1].parts.y;
            tex_u = emitter->tex_u;
            packet->tex0.bytes.u = packet->tex1.bytes.u = tex_u;
            packet->tex2.bytes.u = packet->tex3.bytes.u = tex_u + emitter->tex_width;
            tex_v = emitter->tex_v;
            packet->tex0.bytes.v = packet->tex2.bytes.v = tex_v;
            packet->tex1.bytes.v = packet->tex3.bytes.v = tex_v + emitter->tex_height;
            addPrim(&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], packet);
        }

        next_node = NODE_HEADER(node)->chain_next;
        if (next_node == NULL) {
            break;
        }
        node = NODE_BODY(next_node);
    }

    return 0;
}

/* Flies the emitter to the player's attachment point, animates it and scatters particles. */
void update_player_fragment_emitter(TargetFragmentEmitterBody *effect) {
    SVECTOR attachment_offset;
    s32 last_particle;
    s32 particle_index;
    void *source;
    TimedSpellBody *owner;
    SpriteFrameState *approach_sprite;
    SpriteFrameState *approach_target;
    SpriteFrameState *follow_sprite;
    SpriteFrameState *follow_target;
    ObjectNodeHeader *particle;
    FragmentSpawningEffectBody *particle_state;
    SpriteFrameState *sprite;
    void (*update_callback)(FragmentSpawningEffectBody *, ObjectPosition *, SpriteFrameState *);
    SpriteSourceEntry *fragment_frame;

    owner = effect->spell;
    effect->frame++;
    owner->particle_flags |= SPELL_PART_ALIVE;
    last_particle = FRAGMENT_NONE;
    switch (effect->phase) {
    case FRAGMENT_SETUP:
        effect->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
        effect->clut = GetClut(192, DUNGEON_EFFECT_CLUT_Y);
        effect->tex_width = effect->tex_height = EFFECT_STRIP_CELL_SPAN;
        effect->frame = FRAGMENT_FIRST_FRAME;
        effect->size = 0x30;
        effect->phase++;
    /* fallthrough */
    case FRAGMENT_APPROACH:
        last_particle = FRAGMENT_APPROACH_BURST_LAST;
        approach_sprite = &reference_tile_object;
        approach_target = approach_sprite;
        if (get_sprite_attachment_offset(approach_target->source, approach_target, &attachment_offset, 0) != NULL) {
            effect->x.v += ((attachment_offset.vx + view_reference_entity.x.w.i) - effect->x.w.i) << 14;
            effect->y.v += ((attachment_offset.vy + view_reference_entity.y.w.i) - effect->y.w.i) << 14;
            effect->z.v += ((attachment_offset.vz + view_reference_entity.z.w.i) - effect->z.w.i) << 14;
            effect->z.v -=
                rsin((effect->frame << 11) / FRAGMENT_APPROACH_END) << 9;
        }
        if (effect->frame >= FRAGMENT_APPROACH_END) {
            effect->timer = 16;
            effect->phase++;
        }
        break;

    case FRAGMENT_TRACK_AND_GROW:
        last_particle = FRAGMENT_GROW_BURST_LAST;
        if (effect->frame >= FRAGMENT_REDUCE_EMISSION) {
            last_particle = FRAGMENT_SPARSE_BURST_LAST;
        }
        effect->size += 2;
        follow_sprite = &reference_tile_object;
        follow_target = follow_sprite;
        if (get_sprite_attachment_offset(follow_target->source, follow_target, &attachment_offset, 0) != NULL) {
            effect->x.v += ((attachment_offset.vx + view_reference_entity.x.w.i) - effect->x.w.i) << 15;
            effect->y.v += ((attachment_offset.vy + view_reference_entity.y.w.i) - effect->y.w.i) << 15;
            effect->z.v += ((attachment_offset.vz + view_reference_entity.z.w.i) - effect->z.w.i) << 15;
        }
        if (effect->frame >= FRAGMENT_LOOP_END) {
            effect->frame = FRAGMENT_LOOP_FIRST;
        }
        effect->timer--;
        if ((effect->timer <= 0) &&
            (effect->frame == FRAGMENT_LOOP_LAST)) {
            effect->phase++;
        }
        break;

    case FRAGMENT_FINAL_BURST:
        last_particle = FRAGMENT_FINAL_BURST_LAST;
        if (effect->frame == FRAGMENT_LAST_FRAME) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    particle_index = last_particle;

    effect->tex_u = ((effect->frame & 3) << 5) + EFFECT_STRIP_U_ORIGIN;
    effect->tex_v =
        ((effect->frame >> 2) << 5) + 128;
    if (particle_index >= 0) {
        update_callback = mark_owner_while_sprite_animates;
        fragment_frame = &secondary_sprite;
        do {
            particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != NULL) {
                particle->update_callback = update_callback;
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
                sprite->frame_entry = fragment_frame;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                source = fragment_frame->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = COLOR_NEUTRAL;
                sprite->source = source;
                particle_state->spell = effect->spell;
                particle_state->state = 0;
            }
            particle_index -= 1;
        } while (particle_index >= 0);
    }
}

/* Marks the owner and removes the sprite after its animation completes. */
void mark_owner_while_sprite_animates(FragmentSpawningEffectBody *effect, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    TimedSpellBody *owner = effect->spell;

    owner->particle_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(effect);
    }
}

/* The radial grid uses the same dimensions for screen_grid and the scratchpad shade array. */
enum RadialGridLayout {
    RADIAL_GRID_CENTER_CELL = 7, /* Start the square at the center cell and reach the edge after seven ticks */
    RADIAL_GRID_LAST_VERTEX = 15, /* The last vertex bounds the far edge of the outermost cells */
    RADIAL_GRID_SIDE = 16, /* Project this many vertices per side and store shades with this row stride */
};

/* Ages the grid of an area strike spell: sets its center and corner on the first update and removes it 32 updates
 * later. */
void update_radial_grid_age(RadialGridEffectBody *body) {
    s32 tile_x;
    s32 tile_y;
    s32 offset_tile_x;
    s32 offset_tile_y;

    body->owner->particle_flags |= SPELL_PART_ALIVE;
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
        body->origin_x = (offset_tile_x - RADIAL_GRID_CENTER_CELL) << TILE_SHIFT;
        body->origin_y = (offset_tile_y - RADIAL_GRID_CENTER_CELL) << TILE_SHIFT;
        body->initialized++;
    }
    if (body->age >= 32) {
        NODE_MARK_REMOVE(body);
    }
}

/* Draw fading radial grids of shaded quads for the linked effects. */
s32 draw_fading_radial_effect_grid(RadialGridEffectBody *grid, ObjectPosition *unused_position,
                                   SpriteFrameState *unused_sprite) {
    SVECTOR vertex;
    s32 screen_grid[RADIAL_GRID_SIDE][RADIAL_GRID_SIDE];
    s32 cue_or_brightness;
    s32 projection_flags;
    RadialGridEffectBody *effect;
    ObjectNodeHeader *next_node;
    GameWork *gw = &g_game_work;
    /* The scratchpad holds one packed shade for each of the 16 by 16 vertices. */
    u32 *shades = (u32 *)0x1F800000;
    s32 grid_last = RADIAL_GRID_LAST_VERTEX;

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

        effect = grid;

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

        for (row = 0; row < RADIAL_GRID_SIDE; row++) {
            s32 column;
            for (column = 0; column < RADIAL_GRID_SIDE; column++) {
                s32 distance;
                s32 shade;
                s32 column_offset = column << TILE_SHIFT;

                vertex.vx = effect->origin_x + column_offset;
                vertex.vy = effect->origin_y + row * TILE_SIZE;
                vertex.vz = effect->origin_z;
                RotTransPers(&vertex, &screen_grid[column][row],
                             &cue_or_brightness, &projection_flags);

                vertex.vx -= effect->center_x;
                vertex.vy -= effect->center_y;
                distance = SquareRoot0(vertex.vx * vertex.vx + vertex.vy * vertex.vy);
                shade = rsin(
                    100 * (distance >> 2) -
                    (effect->age << 8));
                cue_or_brightness = (shade >> 7) + 32;
                cue_or_brightness = cue_or_brightness * (32 - effect->age) / 32;
                (shades + column)[row * RADIAL_GRID_SIDE] =
                    cue_or_brightness + (cue_or_brightness << 8) + (cue_or_brightness << 16);
            }
        }

        age = effect->age;

        if (age < RADIAL_GRID_CENTER_CELL) {
            first_cell = RADIAL_GRID_CENTER_CELL - age;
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

                        quad->color0.word = (shades + column)[row * RADIAL_GRID_SIDE];
                        quad->color1.word = (shades + column)[row * RADIAL_GRID_SIDE + RADIAL_GRID_SIDE];
                        quad->color2.word = (shades + column)[row * RADIAL_GRID_SIDE + 1];
                        quad->color3.word = (shades + column)[row * RADIAL_GRID_SIDE + 17];
                        SetPolyG4((POLY_G4 *)quad);
                        SetSemiTrans(quad, GPU_SEMITRANS_ON);

                        quad->xy0.word = screen_grid[column][row];
                        quad->xy1.word = screen_grid[column][row + 1];
                        quad->xy2.word = screen_grid[column + 1][row];
                        quad->xy3.word = screen_grid[column + 1][row + 1];
                        column++;
                        last_vertex = RADIAL_GRID_LAST_VERTEX;
                        column_limit = last_vertex - first_cell;

                        addPrim(&gw->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], quad);
                    } while (column < column_limit);
                }
                row++;
            } while (row < saved_row_limit);
        }

        draw_mode = gw->draw_buffer->packetCursor;
        gw->draw_buffer->packetCursor = draw_mode + 1;
        SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_SUBTRACT, 0, 0) & 0xFFFF, NULL);
        addPrim(&gw->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], draw_mode);

        next_node = NODE_HEADER(grid)->chain_next;
        if (next_node == NULL) break;
        grid = NODE_BODY(next_node);
    } while (1);

    return 0;
}
