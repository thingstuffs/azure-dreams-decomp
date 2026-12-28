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
void (*const dungeon_1840800_entry)(GroundTrailSpell *, ObjectPosition *, SpriteFrameState *) = update_noabreath_spell;

/* spell.phase of the spell with the trail on the ground. */
enum GroundTrailSpellPhase {
    GROUND_TRAIL_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim; with the spell and its target off screen go to HIT */
    GROUND_TRAIL_TRAIL = 1, /* run to the target tile and create the trail */
    GROUND_TRAIL_TRAIL_END = 2, /* with a target go on for five ticks more */
    GROUND_TRAIL_HIT = 3, /* do the damage */
    GROUND_TRAIL_WAIT = 4, /* wait 16 ticks */
    GROUND_TRAIL_FINISH = 5, /* wait until no part was updated, then remove */
};

/* Moves an attack toward its target, spawns trailing effects, and applies the hit. */
void update_noabreath_spell(GroundTrailSpell *spell, ObjectPosition *motion, SpriteFrameState *sprite) {
    GroundTrailSpell *state_obj;
    ObjectNodeHeader *owner;
    SpriteFrameState *source;
    ActorRecord *actor;
    ActorRecord *target;
    SpriteFrameState *target_data;
    GroundTrailParticle *effect_data;
    ObjectNodeHeader *effect;
    SpriteFrameState *actor_data;
    s32 step_x;
    s32 step_y;
    s32 distance_or_script;
    s32 abs_y;
    s32 dir_offset;
    s32 coord_x;
    s32 velocity_y;
    s32 phase;
    s32 end_x;
    s32 coord_y;
    u16 duration;
    s32 search_mode;
    state_obj = spell;
    source = sprite;
    actor = state_obj->spell.caster;
    owner = NODE_HEADER(actor);
    coord_x = actor->creature.facing >> 8;
    dir_offset = coord_x & 0xE;
    actor_data = NODE_HEADER(actor)->sprite;
    step_x = dir_step_x[dir_offset >> 1];
    step_y = dir_step_y[dir_offset / 2];
    if (spell->spell.phase == GROUND_TRAIL_TRAIL) {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        coord_x = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
            owner->position->z.w.i - 0x30);
        if (coord_x < TERRAIN_NO_FLOOR) {
            motion->z.w.i = coord_x;
        }
    }
    phase = state_obj->spell.phase;
    state_obj->phase_ticks--;
    switch (phase) {
    case GROUND_TRAIL_WAIT_RELEASE:
        if (!(*state_obj->spell.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        search_mode = get_spell_range(SPELL_NOABREATH) << 0x10;
        end_x = actor_data->tile_x;
        target = scan_actor_along_heading(actor, end_x, actor_data->tile_y,
                                                    actor->creature.facing, search_mode >> 0x10);
        actor->creature.target = target;
        if (target == 0) {
            distance_or_script = 0;
            while (distance_or_script < 2) {
                coord_x = tile_center(actor_data->tile_x + step_x * distance_or_script);
                coord_y = tile_center(actor_data->tile_y + step_y * distance_or_script);
                effect = (ObjectNodeHeader *)(coord_x & 0xFFFF);
                if (check_enabled_neighbor_height((u32)effect, (u16)coord_y,
                    sample_terrain_surface_height((u32)effect, coord_y, TERRAIN_FROM_TOP),
                    actor->creature.facing, actor->creature.target) != 0) {
                    break;
                }
                distance_or_script++;
            }
            actor->creature.target_tile_x = actor_data->tile_x + (step_x * distance_or_script);
            actor->creature.target_tile_y = actor_data->tile_y + (step_y * distance_or_script);
        } else {
            target_data = NODE_HEADER(target)->sprite;
            actor->creature.target_tile_x = target_data->tile_x;
            actor->creature.target_tile_y = target_data->tile_y;
            if (target_data->flags & SPRITE_OFFSCREEN) {
                if (source->flags & SPRITE_OFFSCREEN) {
                    goto start_hit;
                }
            }
        }

        end_x = actor->creature.target_tile_x;
        abs_y = actor->creature.target_tile_y;
        phase = actor_data->tile_x;
        coord_x = end_x - phase;
        coord_y = abs_y - actor_data->tile_y;
        distance_or_script = abs(coord_x);
        abs_y = coord_y;
        abs_y = abs(abs_y);
        if (distance_or_script < abs_y) {
            distance_or_script = abs_y;
        }
        state_obj->phase_ticks = distance_or_script * 0xC;
        motion->x.v = tile_center(actor_data->tile_x) << 0x10;
        motion->y.v = tile_center(actor_data->tile_y) << 0x10;
        motion->velocity_x.v = (step_x << 0x16) / 12;
        motion->velocity_y.v = (step_y << 0x16) / 12;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        state_obj->spell.phase++;
        return;

    case GROUND_TRAIL_TRAIL:
    case GROUND_TRAIL_TRAIL_END:
        motion->velocity_z.v += 0x100;
        coord_y = 0;
        if (actor->creature.target == 0) {
            coord_y = -1;
        }
        coord_x = 2;
        distance_or_script = (s32)&update_flickering_effect_vertices;
next_effect:
        effect = allocate_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect != 0) {
            effect->update_callback = (void *)distance_or_script;
            register_node(effect, draw_jittered_triangle_trails);
            duration = state_obj->phase_ticks;
            effect_data = NODE_BODY(effect);
            effect_data->hit_state = coord_y;
            effect_data->timer = duration;
            effect_data->angle = rand() & ANGLE_MASK;
            effect_data->orbit_angle = motion->velocity_z.v;
            effect_data->x.v = motion->x.v;
            effect_data->y.v = motion->y.v;
            effect_data->z.v = 0;
            effect_data->dx.v = effect_data->initial_dx = motion->velocity_x.v;
            velocity_y = motion->velocity_y.v;
            effect_data->initial_dz = -0x30000;
            effect_data->dz = -0x30000;
            effect_data->initial_dy = velocity_y;
            effect_data->dy.v = velocity_y;
            effect_data->height = motion->z.w.i;
            effect_data->parent = state_obj;
            effect_data->state = state_obj->spell.phase - 1;
        }
        coord_x--;
        if (coord_x >= 0) {
            goto next_effect;
        }
        if (state_obj->phase_ticks > 0) {
            return;
        }
        state_obj->phase_ticks = 5;
        state_obj->spell.phase++;
        if (actor->creature.target != 0) {
            return;
        }
start_hit:
        state_obj->spell.phase = GROUND_TRAIL_HIT;
        return;
    case GROUND_TRAIL_HIT:
        if (actor->creature.target != 0) {
            apply_attack_power_and_element_effects(actor->creature.target, 0x10, state_obj->spell.variant, ACTOR_ELEMENT_WIND, actor->creature.facing,
                actor, 2);
        }
        state_obj->phase_ticks = 0x10;
        state_obj->spell.phase++;
        return;
    case GROUND_TRAIL_WAIT:
        if (state_obj->phase_ticks > 0) {
            return;
        }
        state_obj->spell.phase++;
        return;
    case GROUND_TRAIL_FINISH:
        if (state_obj->child_flags & SPELL_PART_ALIVE) {
            state_obj->child_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(state_obj);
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
    VertexTransformRequest packet;

    obj->parent->child_flags |= SPELL_PART_ALIVE;
    old_timer = obj->timer--;
    if (old_timer < 0) {
        obj->state++;
        switch (obj->state) {
        case 1:
            obj->timer = 5;
            if (obj->hit_state >= 0) {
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

    if (obj->state == 1 && obj->timer < 5) {
        obj->hit_state = 1;
        obj->color.c.r += (0xFF - obj->color.c.r) >> 2;
        obj->color.c.g += (COLOR_NEUTRAL_LEVEL - obj->color.c.g) >> 2;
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
                  - (obj->z.w.i << 2))) & ANGLE_MASK;

    if (obj->z.v < (s32)0xFFD00000 || obj->state == 3) {
        NODE_MARK_REMOVE(obj);
    }

    if (obj->state == 0) {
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

    if (obj->state < 2) {
        VertexTransformRequest *packet_ptr;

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

        packet.source = obj->vertices;
        packet.destination = obj->vertices;
        packet.rotation.vx = packet.rotation.vy = 0;
        packet.rotation.vz = obj->angle;
        packet.translation.vx = obj->x.w.i
        + (rcos(obj->orbit_angle
            + (obj->z.w.i << 4)) >> 8);
        packet.translation.vy = obj->y.w.i
        + (rsin(obj->orbit_angle
            + (obj->z.w.i << 4)) >> 8);
        packet_ptr = &packet;
        z_offset = (u16)obj->z.w.i;
        packet_height = obj->height + (z_offset << 1);
        packet.translation.vz = packet_height;
        packet.count = 4;
        packet.rotation_mode = 0;
        transform_rotated_vertices(packet_ptr);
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
            SetSemiTrans(triangle, 1);

            blend_mode = BLEND_RATE_ADD_QUARTER;
            if (item_data->hit_state > 0) {
                blend_mode = BLEND_RATE_ADD;
            }
            SetDrawMode(draw_mode, 0, 0,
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
