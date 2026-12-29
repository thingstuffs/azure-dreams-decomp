#include "dungeon/effect/projected_quad_scratch.h"
#include "shared/audio_commands.h"
/* Targeted attack motion, flickering effect vertices, and jittered triangle trails. */
#include "modules/dungeon_ovl_1840800.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_property_flags.h"
#include "dungeon/actor.h"
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libc.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/spell_ids.h"

/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */
void (*const dungeon_1840800_entry)(TimedSpellBody *, ObjectPosition *, SpriteFrameState *) = update_noabreath_spell;

/* spell.phase of the spell with the trail on the ground. */
enum GroundTrailSpellPhase {
    GROUND_TRAIL_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim; with the spell and its target off screen go to HIT */
    GROUND_TRAIL_TRAIL = 1, /* run to the target tile and create the trail */
    GROUND_TRAIL_TRAIL_END = 2, /* with a target go on for five ticks more */
    GROUND_TRAIL_HIT = 3, /* do the damage */
    GROUND_TRAIL_WAIT = 4, /* wait 16 ticks */
    GROUND_TRAIL_FINISH = 5, /* wait until no part was updated, then remove */
};

/* GroundTrailParticle.hit_state controls the hit pause and the blend rate. */
enum GroundTrailHitState {
    GROUND_BLEND_NO_TARGET = -1, /* Skip the hit pause when the caster has no target */
    GROUND_BLEND_PENDING = 0, /* Allow the hit pause and use quarter addition until the flare */
    GROUND_BLEND_FLARE = 1, /* Switch to additive blending as the particle flares at the target */
};

/* Moves an attack toward its target, spawns trailing effects, and applies the hit. */
void update_noabreath_spell(TimedSpellBody *spell, ObjectPosition *motion, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    ObjectNodeHeader *caster_node = NODE_HEADER(caster);
    s32 i = FACING_DIRECTION(caster->creature.facing);
    SpriteFrameState *caster_sprite = NODE_HEADER(caster)->sprite;
    s32 step_x = dir_step_x[i];
    s32 step_y = dir_step_y[i];
    SpriteFrameState *target_sprite;
    ObjectNodeHeader *node;
    GroundTrailParticle *trail_particle;
    s32 distance;
    s32 y;

    if (spell->effect.phase == GROUND_TRAIL_TRAIL) {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        i = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, caster_node->position->z.w.i - 0x30);
        if (i < TERRAIN_NO_FLOOR) {
            motion->z.w.i = i;
        }
    }
    spell->ticks_left--;
    switch (spell->effect.phase) {
    case GROUND_TRAIL_WAIT_RELEASE:
        if (!(*spell->effect.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        caster->creature.target = scan_actor_along_heading(caster, caster_sprite->tile_x, caster_sprite->tile_y,
            caster->creature.facing, get_spell_range(SPELL_NOABREATH));
        if (caster->creature.target == 0) {
            for (distance = 0; distance < 2; distance++) {
                i = tile_center(caster_sprite->tile_x + step_x * distance);
                y = tile_center(caster_sprite->tile_y + step_y * distance);
                if (check_enabled_neighbor_height((u16)i, (u16)y, sample_terrain_surface_height(i, y, TERRAIN_FROM_TOP),
                    caster->creature.facing, caster->creature.target) != 0) {
                    break;
                }
            }
            caster->creature.target_tile_x = caster_sprite->tile_x + step_x * distance;
            caster->creature.target_tile_y = caster_sprite->tile_y + step_y * distance;
        } else {
            node = NODE_HEADER(caster->creature.target);
            target_sprite = node->sprite;
            caster->creature.target_tile_x = target_sprite->tile_x;
            caster->creature.target_tile_y = target_sprite->tile_y;
            if ((target_sprite->flags & SPRITE_OFFSCREEN) && (sprite->flags & SPRITE_OFFSCREEN)) {
                spell->effect.phase = GROUND_TRAIL_HIT;
                return;
            }
        }
        i = caster->creature.target_tile_x - caster_sprite->tile_x;
        y = caster->creature.target_tile_y - caster_sprite->tile_y;
        distance = abs(i);
        if (distance < abs(y)) {
            distance = abs(y);
        }
        spell->ticks_left = distance * 12;
        motion->x.v = tile_center(caster_sprite->tile_x) << 16;
        motion->y.v = tile_center(caster_sprite->tile_y) << 16;
        motion->velocity_x.v = (step_x << 22) / 12;
        motion->velocity_y.v = (step_y << 22) / 12;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        spell->effect.phase++;
        return;

    case GROUND_TRAIL_TRAIL:
    case GROUND_TRAIL_TRAIL_END:
        motion->velocity_z.v += 0x100;
        y = GROUND_BLEND_PENDING;
        if (caster->creature.target == 0) {
            y = GROUND_BLEND_NO_TARGET;
        }
        for (i = 2; i >= 0; i--) {
            node = allocate_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (node != 0) {
                node->update_callback = update_flickering_effect_vertices;
                register_node(node, draw_jittered_triangle_trails);
                trail_particle = NODE_BODY(node);
                trail_particle->timer = spell->ticks_left;
                trail_particle->hit_state = y;
                trail_particle->angle = rand() & ANGLE_MASK;
                trail_particle->orbit_angle = motion->velocity_z.v;
                trail_particle->x.v = motion->x.v;
                trail_particle->y.v = motion->y.v;
                trail_particle->z.v = 0;
                trail_particle->dx.v = trail_particle->initial_dx = motion->velocity_x.v;
                trail_particle->dy.v = trail_particle->initial_dy = motion->velocity_y.v;
                trail_particle->dz = trail_particle->initial_dz = -0x30000;
                trail_particle->height = motion->z.w.i;
                trail_particle->parent = spell;
                trail_particle->state = spell->effect.phase - 1;
            }
        }
        if (spell->ticks_left > 0) {
            return;
        }
        spell->ticks_left = 5;
        spell->effect.phase++;
        if (caster->creature.target == 0) {
            spell->effect.phase = GROUND_TRAIL_HIT;
        }
        return;

    case GROUND_TRAIL_HIT:
        if (caster->creature.target != 0) {
            apply_attack_power_and_element_effects(caster->creature.target, 0x10, spell->effect.variant, ACTOR_ELEMENT_WIND,
                caster->creature.facing, caster, 2);
        }
        spell->ticks_left = 0x10;
        spell->effect.phase++;
        return;

    case GROUND_TRAIL_WAIT:
        if (spell->ticks_left > 0) {
            return;
        }
        spell->effect.phase++;
        return;

    case GROUND_TRAIL_FINISH:
        if (spell->particle_flags & SPELL_PART_ALIVE) {
            spell->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(spell);
        return;
    }
}



/* GroundTrailParticle.state controls particle motion and lifetime. */
enum GroundTrailParticleState {
    GROUND_PART_DRIFT = 0, /* Advance the particle in X and Y while its vertices rise and rotate */
    GROUND_PART_FLARE = 1, /* Pause over the target and brighten the particle before fading */
    GROUND_PART_FADE = 2, /* Dim the particle and move its existing vertices instead of rebuilding them */
    GROUND_PART_RETIRE = 3, /* Mark the particle for removal after the fade */
};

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
    s32 translation_z;
    VertexTransformRequest transform;

    obj->parent->particle_flags |= SPELL_PART_ALIVE;
    old_timer = obj->timer--;
    if (old_timer < 0) {
        obj->state++;
        switch (obj->state) {
        case GROUND_PART_FLARE:
            obj->timer = 5;
            if (obj->hit_state >= GROUND_BLEND_PENDING) {
                break;
            }
            obj->state++;
                                    /* fall through */
        case GROUND_PART_FADE:
            obj->timer = 12;
            obj->dx.v *= 2;
            obj->dy.v *= 2;
            break;
        }
    }

    if (obj->state == GROUND_PART_FLARE && obj->timer < 5) {
        obj->hit_state = GROUND_BLEND_FLARE;
        obj->color.c.r += (COLOR_CHANNEL_MAX - obj->color.c.r) >> 2;
        obj->color.c.g += (COLOR_NEUTRAL_LEVEL - obj->color.c.g) >> 2;
    } else if (obj->state < GROUND_PART_FADE) {
        height_or_index = (-obj->z.w.i >> 2) + 15;
        if (height_or_index < 16) {
            height_or_index = 16;
        }
        obj->color.c.r = (((rand() & 15) + 0xBE) << 4) / height_or_index;
        obj->color.c.g = (((rand() & 15) + 0x91) << 4) / height_or_index;
        obj->color.c.b = (((rand() & 15) + 10) << 4) / height_or_index;
    }

    obj->angle = (obj->angle + ((rand() & 0xFF)
                  - (obj->z.w.i << 2))) & ANGLE_MASK;

    if (obj->z.v < (s32)0xFFD00000 || obj->state == GROUND_PART_RETIRE) {
        NODE_MARK_REMOVE(obj);
    }

    if (obj->state == GROUND_PART_DRIFT) {
        obj->x.v += obj->dx.v;
        obj->y.v += obj->dy.v;
    }

    query_height = obj->height;
    query_height -= 0x30;
    query_height = (s16)query_height;
    height_or_index = sample_terrain_surface_height(obj->x.w.i, obj->y.w.i, query_height);
    if (height_or_index < TERRAIN_NO_FLOOR) {
        obj->height = height_or_index;
    }

    if (obj->state < GROUND_PART_FADE) {
        VertexTransformRequest *request;

        obj->dz += 0x1700;
        obj->z.v += obj->dz;

        height_or_index = -obj->z.w.i;
        size_random = rand();
        vertex_size = (height_or_index >> 1) + ((height_or_index >> 3) * (height_or_index >> 4));
        height_or_index = 3;
        size_random &= 7;
        size_random += 8;
        vertex_extent = vertex_size + size_random;
        obj->vertices[0].vx = obj->vertices[1].vy = vertex_extent;

        size_random = rand();
        size_jitter = (size_random & 7) + 8;
        obj->vertices[2].vx = obj->vertices[3].vy = -(vertex_size + size_jitter);
        obj->vertices[0].vy = obj->vertices[1].vx = obj->vertices[2].vy = obj->vertices[3].vx = 0;
        obj->orbit_angle += 0x100;

        do {
            obj->vertices[height_or_index].vz = rand() & 15;
        } while (--height_or_index >= 0);

        transform.source = obj->vertices;
        transform.destination = obj->vertices;
        transform.rotation.vx = transform.rotation.vy = 0;
        transform.rotation.vz = obj->angle;
        transform.translation.vx = obj->x.w.i
        + (rcos(obj->orbit_angle
            + (obj->z.w.i << 4)) >> 8);
        transform.translation.vy = obj->y.w.i
        + (rsin(obj->orbit_angle
            + (obj->z.w.i << 4)) >> 8);
        request = &transform;
        z_offset = (u16)obj->z.w.i;
        translation_z = obj->height + (z_offset << 1);
        transform.translation.vz = translation_z;
        transform.count = 4;
        transform.rotation_mode = VERTEX_ROT_MATRIX;
        transform_rotated_vertices(request);
        return;
    }

    obj->color.c.r -= obj->color.c.r >> 2;
    obj->color.c.g -= obj->color.c.g >> 2;
    obj->color.c.b -= obj->color.c.b >> 2;
    if (obj->timer < 10) {
        height_or_index = 3;
        do {
            obj->vertices[height_or_index].vx += obj->dx.w.i;
            obj->vertices[height_or_index].vy += obj->dy.w.i;
        } while (--height_or_index >= 0);
    }
}




/* Draw four jittered triangles per linked item into the ordering table. */
s32 draw_jittered_triangle_trails(GroundTrailParticle *first_item, ObjectPosition *unused_position, SpriteFrameState *unused_sprite)
{
    struct {
        ScratchPair xy;
        s32 projection;
    } screen;
    GroundTrailParticle *list_item;
    GroundTrailParticle *item_data;
    GameWork *render_context;
    DR_MODE *draw_mode;
    TrailTriangle *triangle;
    u32 depth_index;
    s32 point_index;
    s32 blend_mode;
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
            SetSemiTrans(triangle, GPU_SEMITRANS_ON);

            blend_mode = BLEND_RATE_ADD_QUARTER;
            if (item_data->hit_state > GROUND_BLEND_PENDING) {
                blend_mode = BLEND_RATE_ADD;
            }
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF,
                GetTPage(TEXTURE_4BIT, blend_mode, 0, 0) & 0xFFFF, 0);

            depth_index = RotTransPers(&item_data->vertices[point_index],
                &screen.xy.word, &screen.projection, &screen.projection) - 8;

            triangle->x0 = screen.xy.parts.x + (rand() & 1) + 1;
            triangle->y0 = screen.xy.parts.y + (rand() & 1) + 1;
            triangle->x1 = screen.xy.parts.x - (rand() & 1) - 1;
            triangle->y1 = screen.xy.parts.y + (rand() & 1) + 1;
            triangle->x2 = screen.xy.parts.x + (rand() & 4) - 2;
            triangle->y2 = screen.xy.parts.y - (rand() & 1) - 1;

            if (depth_index < GPU_ORDER_DEPTH_LIMIT) {
                addPrim(&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth_index], triangle);
                addPrim(&render_context->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth_index], draw_mode);
            }
            point_index--;
        } while (point_index >= 0);

        next = NODE_HEADER(list_item)->chain_next;
        if (next == 0) break;
        list_item = NODE_BODY(next);
    } while (1);

    return 0;
}
