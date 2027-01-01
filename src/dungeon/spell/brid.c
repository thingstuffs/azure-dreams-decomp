/* Brid flies toward a tile, trailing sparks that fade and play a final animation. */
#include "shared/vector.h"
#include "dungeon/spell/brid.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/effect/particle.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "shared/game_work.h"
#include "sdk/libgte_matrix.h"
#include "shared/slus_callbacks.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/spell_ids.h"
#include "dungeon/effect.h"

enum {
    BRID_PART_DELAY = 0,
    BRID_PART_FADE = 1,
    BRID_PART_PLAY_OUT = 2
};
#define BRID_COLUMN_MASK 3

/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */
void (*const brid_entry)(TimedSpriteSpellBody *, ObjectPosition *, SpriteFrameState *) =
    update_brid_spell;

/* spell.phase of the spell with the projectile. */
enum TimedProjectileSpellPhase {
    TIMED_PROJECTILE_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim; with the spell and its target off screen go to HIT */
    TIMED_PROJECTILE_START = 1, /* throw sprites for eight ticks before it flies */
    TIMED_PROJECTILE_FLY = 2, /* fly on to the tile */
    TIMED_PROJECTILE_HIT = 3, /* do the damage */
    TIMED_PROJECTILE_HIDE = 4, /* take the sprite out of the draw list */
    TIMED_PROJECTILE_FINISH = 5, /* wait until no part was updated and the count has run out, then remove */
};

/* Updates a projectile effect, spawning particles and moving toward its target before impact and cleanup. */
void update_brid_spell(TimedSpriteSpellBody *effect, ObjectPosition *motion, SpriteFrameState *effect_sprite) {
    ActorRecord *caster;
    ObjectNodeHeader *child;
    SpriteFrameState *sprite;
    ProjectileParticle *particle_data;
    s32 index_or_x;
    ProjectileTargetTransform target_pos;
    SVECTOR launch_offset;
    ObjectNodeHeader *caster_obj;
    SpriteFrameState *caster_sprite;
    ActorRecord *target;
    s32 step_x;
    s32 step_y;
    s32 range;
    s32 facing_or_tile;
    s32 abs_dy;
    s32 tile_x_probe_y_or_dy;
    s32 distance;

    s32 direction_index;
    caster = effect->spell.caster;
    facing_or_tile = (u16)caster->creature.facing;
    caster_obj = NODE_HEADER(caster);
    sprite = NODE_HEADER(caster)->sprite;
    caster_sprite = sprite;
    direction_index = FACING_DIRECTION(facing_or_tile);
    step_x = dir_step_x[direction_index];
    step_y = dir_step_y[direction_index];

    if (effect->spell.phase >= TIMED_PROJECTILE_START && effect->spell.phase <= TIMED_PROJECTILE_HIT) {
        for (index_or_x = 9; index_or_x >= 0; index_or_x--) {
            child = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (child != NULL) {
                sprite = child->sprite;
                child->update_callback = move_and_fade_projectile_particle;
                child->position->x.v =
                    motion->x.v + (((rand() & 0x3FF) - 511) << 9);
                child->position->y.v =
                    motion->y.v + (((rand() & 0x3FF) - 511) << 9);
                child->position->z.v =
                    motion->z.v + (((rand() & 0x3FF) - 511) << 9);
                if (effect->spell.phase == TIMED_PROJECTILE_FLY) {
                    child->position->velocity_x.v =
                        motion->velocity_x.v >> 2;
                    child->position->velocity_y.v =
                        motion->velocity_y.v >> 2;
                    child->position->x.v +=
                        (step_x << 21) -
                        (((step_x * effect->phase_ticks) << 20) / 12);
                    child->position->y.v +=
                        (step_y << 21) -
                        (((step_y * effect->phase_ticks) << 20) / 12);
                    particle_data = NODE_BODY(child);
                } else {
                    particle_data = NODE_BODY(child);
                }
                child->position->velocity_z.v = -rand() << 1;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                if (rand() & 1) {
                    sprite->flags |= SPRITE_FLIP_X;
                }
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->frame_entry = &secondary_sprite;
                sprite->source = secondary_sprite.source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = 0x3030C0;
                particle_data->parent = effect;
                particle_data->phase = 0;
                particle_data->timer = rand() & 3;
                particle_data->fade_step = index_or_x + 40;
                particle_data->target_tile_x = caster->creature.target_tile_x;
                particle_data->target_tile_y = caster->creature.target_tile_y;
            }
        }
    }

    effect->travel_ticks--;
    switch (effect->spell.phase) {
    case TIMED_PROJECTILE_WAIT_RELEASE:
        if ((*effect->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        if (get_sprite_attachment_offset(caster_obj->sprite->source,
                                         caster_obj->sprite, &launch_offset, 0) == NULL) {
            launch_offset.vx = launch_offset.vy = 0;
            launch_offset.vz = (caster_sprite->flags & SPRITE_OFFSCREEN) ? -48 : 0;
        }
        motion->x.v = caster_obj->position->x.v + (launch_offset.vx << 16);
        motion->y.v = caster_obj->position->y.v + (launch_offset.vy << 16);
        motion->z.v = caster_obj->position->z.v + (launch_offset.vz << 16);
        register_node(NODE_HEADER(effect), draw_animated_projectile_quads);
        range = get_spell_range(SPELL_BRID);
        tile_x_probe_y_or_dy = caster_sprite->tile_x;
        target = scan_actor_along_heading(caster, tile_x_probe_y_or_dy,
                                          caster_sprite->tile_y,
                                          caster->creature.facing, range);
        caster->creature.target = target;
        if (target == NULL) {
            for (distance = 0; distance < get_spell_range(SPELL_BRID); distance++) {
                index_or_x = (caster_sprite->tile_x + step_x * distance) * TILE_SIZE + TILE_SIZE / 2;
                tile_x_probe_y_or_dy = (caster_sprite->tile_y + step_y * distance) * TILE_SIZE + TILE_SIZE / 2;
                if (check_enabled_neighbor_height((u16)index_or_x, (u16)tile_x_probe_y_or_dy,
                                                  sample_terrain_surface_height((u16)index_or_x,
                                                                                (u16)tile_x_probe_y_or_dy,
                                                                                caster_obj->position->z.w.i - 128),
                                                  caster->creature.facing, caster->creature.target) != 0) {
                    break;
                }
            }
            caster->creature.target_tile_x = caster_sprite->tile_x + step_x * distance;
            caster->creature.target_tile_y = caster_sprite->tile_y + step_y * distance;
        } else {
            sprite = NODE_HEADER(target)->sprite;
            if ((sprite->flags & SPRITE_OFFSCREEN) && (effect_sprite->flags & SPRITE_OFFSCREEN)) {
                effect->spell.phase = TIMED_PROJECTILE_HIT;
                return;
            }
            caster->creature.target_tile_x = sprite->tile_x;
            caster->creature.target_tile_y = sprite->tile_y;
        }
        facing_or_tile = caster->creature.target_tile_x;
        target_pos.x.w.i = tile_center(facing_or_tile);
        facing_or_tile = caster->creature.target_tile_y;
        target_pos.y.w.i = tile_center(facing_or_tile);
        target_pos.z.w.i = sample_terrain_surface_height(target_pos.x.w.i, target_pos.y.w.i,
                                                         caster_obj->position->z.w.i - 48);
        if (target_pos.z.w.i >= TERRAIN_NO_FLOOR) {
            target_pos.z.w.i = caster_obj->position->z.w.i;
        }
        target_pos.z.w.i -= 48;
        index_or_x = target_pos.x.w.i - motion->x.w.i;
        tile_x_probe_y_or_dy = target_pos.y.w.i - motion->y.w.i;
        distance = abs(index_or_x);
        abs_dy = abs(tile_x_probe_y_or_dy);
        if (distance < abs_dy) {
            distance = abs_dy;
        }
        effect->travel_ticks = distance / 8 + 1;
        motion->velocity_x.v = (index_or_x << 16) / effect->travel_ticks;
        motion->velocity_y.v = (tile_x_probe_y_or_dy << 16) / effect->travel_ticks;
        motion->velocity_z.v = (target_pos.z.v - motion->z.v) /
                               effect->travel_ticks;
        effect->phase_ticks = 8;
        effect->travel_ticks += effect->phase_ticks;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        effect->spell.phase++;
        return;

    case TIMED_PROJECTILE_START:
        effect->phase_ticks--;
        if (effect->phase_ticks > 0) {
            return;
        }
        effect->phase_ticks = 12;
        effect->spell.phase++;
        return;

    case TIMED_PROJECTILE_FLY:
        effect->phase_ticks--;
        if (effect->phase_ticks > 0) {
            motion->velocity_x.v += step_x << 16;
            motion->velocity_y.v += step_y << 16;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (motion->x.w.i / TILE_SIZE == caster->creature.target_tile_x &&
            motion->y.w.i / TILE_SIZE == caster->creature.target_tile_y) {
            effect->travel_ticks = 0;
        }
        if (effect->travel_ticks > 0) {
            return;
        }
        effect->spell.phase++;
        motion->velocity_x.v = step_x << 16;
        motion->velocity_y.v = step_y << 16;
        return;

    case TIMED_PROJECTILE_HIT:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (caster->creature.target != NULL) {
            apply_attack_power_and_element_effects(caster->creature.target, 10, effect->spell.variant,
                                                   ACTOR_ELEMENT_FIRE, caster->creature.facing, caster, 2);
        }
        effect->travel_ticks = 16;
        effect->spell.phase++;
        return;

    case TIMED_PROJECTILE_HIDE:
        unlink_node(NODE_HEADER(effect));
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        effect->spell.phase++;
        return;

    case TIMED_PROJECTILE_FINISH:
        if (effect->child_flags & SPELL_PART_ALIVE) {
            effect->child_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        if (effect->travel_ticks > 0) {
            return;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(effect);
        return;
    }
}

/* Advance the animation and enqueue a textured quad at the projected position. */
s32 draw_animated_projectile_quads(TimedSpriteSpellBody *render_record, ObjectPosition *position,
                                   SpriteFrameState *unused_sprite) {
    SVECTOR world_point;
    PackedScreenPoint screen[2];
    GameWork *render_state = &g_game_work;
    s32 half_width;
    TimedSpriteSpellBody *frame_record;
    ObjectNodeHeader *next;
    u32 depth;
    s32 endpoint;
    s32 height;
    POLY_FT4 *poly;

    for (;;) {
        world_point.vx = position->x.w.i;
        frame_record = render_record;
        world_point.vy = position->y.w.i;
        world_point.vz = position->z.w.i - 14;

        for (endpoint = 0; endpoint < 2; endpoint++) {
            depth = RotTransPers(&world_point, &screen[endpoint].word, &half_width, &half_width) - 8;
            world_point.vz += 28;
        }

        height = screen[0].parts.y - screen[1].parts.y;
        if (++frame_record->frame >= 12) {
            frame_record->frame = 8;
        }

        if (depth < GPU_ORDER_DEPTH_COUNT) {
            u8 tex_u;
            s32 tex_v;
            poly = render_state->draw_buffer->packetCursor;
            render_state->draw_buffer->packetCursor = poly + 1;
            poly->color.word = COLOR_NEUTRAL;
            SetPolyFT4(poly);
            SetSemiTrans(poly, GPU_SEMITRANS_ON);
            poly->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
            poly->clut = GetClut(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);

            half_width = height >> 1;
            poly->x0 = poly->x1 = screen[0].parts.x + half_width;
            poly->x2 = poly->x3 = screen[0].parts.x - half_width;
            poly->y0 = poly->y2 = screen[0].parts.y;
            poly->y1 = poly->y3 = screen[1].parts.y;

            tex_u = frame_record->frame;
            tex_u = (tex_u & BRID_COLUMN_MASK) << 5;
            poly->u0 = poly->u1 = tex_u;
            poly->u2 = poly->u3 = tex_u + EFFECT_STRIP_CELL_SPAN;
            tex_v = (frame_record->frame >> 2) * 32 - 128;
            poly->v0 = poly->v2 = tex_v;
            poly->v1 = poly->v3 = tex_v + EFFECT_STRIP_CELL_SPAN;

            addPrim(&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], poly);
        }

        next = NODE_HEADER(render_record)->chain_next;
        if (next == NULL) {
            break;
        }
        render_record = NODE_BODY(next);
        position = next->position;
    }
    return 0;
}

/* In draw_animated_projectile_quads the points are projected through screen_base, not through screen
 * directly, to match the original. */

/* Runs a particle of the spell and marks it alive for its parent: after a delay it shrinks and dims, stops at the
 * target tile, plays a last animation and is removed. */
void move_and_fade_projectile_particle(ProjectileParticle *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 state;
    s32 world_x;
    s32 world_y;
    s32 vel_y;
    s32 vel_z;
    s32 pos_x;
    s32 vel_x;
    void *sprite_source;
    s32 timer;
    u8 green_blue;
    TimedSpriteSpellBody *owner;

    pos_x = position->x.v;
    vel_x = position->velocity_x.v;
    vel_y = position->velocity_y.v;
    vel_z = position->velocity_z.v;
    position->x.v = pos_x + vel_x;
    position->y.v += vel_y;
    position->z.v += vel_z;
    owner = effect->parent;
    owner->child_flags |= SPELL_PART_ALIVE;
    world_x = position->x.w.i;
    if ((world_x / TILE_SIZE) == effect->target_tile_x) {
        world_y = position->y.w.i;
        if ((world_y / TILE_SIZE) == effect->target_tile_y) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        }
    }
    state = effect->phase;
    timer = effect->timer - 1;
    effect->timer = timer;
    switch (state) {
    case BRID_PART_DELAY:
        if ((s16)timer > 0) {
            return;
        }
        register_node(NODE_HEADER(effect), project_sprite_chain);
        effect->phase++;
        return;
    case BRID_PART_FADE:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        if (sprite->color.c.r <= effect->fade_step) {
            position->velocity_x.v *= 5;
            position->velocity_y.v *= 5;
            position->velocity_z.v *= 8;
            sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
            sprite->color.word *= 4;
            if (effect->timer & 1) {
                sprite->frame_entry = shared_sprite_entries;
                sprite_source = shared_sprite_entries[0].source;
            } else {
                sprite->frame_entry = &timed_projectile_sprite_entries;
                sprite_source = timed_projectile_sprite_entries.source;
            }
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->source = sprite_source;
            effect->phase++;
        } else {
            sprite->scale_x = sprite->scale_y = (sprite->scale_y - 0x200);
            sprite->color.c.r -= effect->fade_step;
            green_blue = sprite->color.c.b - (effect->fade_step >> 2);
            sprite->color.c.g = sprite->color.c.b = green_blue;
        }
                        /* fall through */
    case BRID_PART_PLAY_OUT:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    default:
        return;
    }
}
