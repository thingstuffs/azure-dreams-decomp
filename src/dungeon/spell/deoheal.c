#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/level/tile_flags.h"
#include "sdk/libgpu_packets.h"
#include "shared/audio_commands.h"
/* Moving radial effects, their line geometry, and timed brightness changes. */
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "dungeon/spell/deoheal.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/actor.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/system.h"
#include "dungeon/monster/flame/strip_piece.h"

#define DEOHEAL_CIRCLE_COORDINATE_COUNT 34
void (*const deoheal_entry)(RadialTargetSpellBody *state_arg, ObjectPosition *motion_arg,
                            SpriteFrameState *draw_info) = update_deoheal_spell;

/* Unless reflected, heals 8 plus a scaled random amount, a quarter more if bit 2 of the current HP is set; limited
 * to the missing HP, shown and applied. */
void apply_random_wind_hp_gain(ActorRecord *entity, s32 variant, ActorRecord *source) {
    if (try_reflect_spell_with_mirror(entity, ACTOR_ELEMENT_WIND, source) == 0) {
        s32 gain_or_flags;
        s16 hp_bit;
        s16 bonus;
        s32 gain;

        gain_or_flags = get_random_scaled_value(variant & 0xFF) + 8;
        hp_bit = entity->creature.hp & 4;
        gain = gain_or_flags;
        if (hp_bit) {
            bonus = (s16)gain_or_flags >> 2;
            gain = gain_or_flags + bonus;
        }
        entity->creature.hp_delta += gain;
        cap_hp_delta_at_max_hp(entity);
        gain_or_flags = POPUP_FLASHING | POPUP_PALETTE_HEAL_OR_EGG;
        create_actor_value_popup(gain_or_flags, entity, entity->creature.hp_delta, POPUP_SHRINK_OUT);
        apply_actor_hp_delta(entity);
    }
}

/* Writes single pixels at VRAM coordinates (832, 256) and (832, 384), then waits for drawing to finish. */
void write_fixed_palette_pixels(void) {
    RECT rect;
    u16 pixel;

    pixel = 0;
    rect.x = 832;
    rect.y = 256;
    rect.w = 1;
    rect.h = 1;
    LoadImage(&rect, (u32 *)&pixel);

    pixel = 0xFC00;
    rect.x = 832;
    rect.y = 384;
    rect.w = 1;
    rect.h = 1;
    LoadImage(&rect, (u32 *)&pixel);

    DrawSync(GPU_SYNC_WAIT);
}

/*
 * Animates the sprite, counts the update in the owner's child_updates and marks itself for removal when the animation
 * is done.
 */
void animate_sprite_once_counting_for_owner(OwnerCounterSpriteBody *effect, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite) {
    effect->owner->child_updates++;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Palette column used by the two sprites created for DeOHeal. */
#define DEOHEAL_CLUT_X 144 /* Give the counter sprite and the height-offset sprite the same palette */

/* Creates a gray sprite at the supplied coordinates and links its update counter to the owner. */
ObjectNodeHeader *create_owner_counter_sprite_effect(RadialTargetSpellBody *owner, ObjectPosition *origin) {
    ObjectNodeHeader *obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    OwnerCounterSpriteBody *effect;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *result;

    if (obj != NULL) {
        obj->update_callback = animate_sprite_once_counting_for_owner;
        sprite = obj->sprite;
        effect = NODE_BODY(obj);
        effect->owner = owner;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);

        sprite->scale_x = sprite->scale_y = ONE;
        sprite->clut = CLUT_ID(DEOHEAL_CLUT_X, EFFECT_PALETTE_ROW_Y);
        sprite->flags |= SPRITE_OWN_CLUT;
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        position->z.w.i = origin->z.w.i;

        result = obj;
        return result;
    } else {
        result = NULL;
        return result;
    }
}

/* Steps a sprite's height, resets its radial position at the height limit, and restarts its completed
   animation. */
void update_height_offset_and_placement(RadialHeightSpriteBody *body, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s32 angle;
    s16 height_offset;

    body->owner->child_updates++;
    height_offset = body->height_offset + body->height_step;
    body->height_offset = height_offset;
    if (height_offset < -128) {
        angle = rand() % ANGLE_FULL_TURN;
        position->x.w.i = body->origin_x + ((rsin(angle) * 2) >> 8);
        position->y.w.i = body->origin_y + ((rcos(angle) * 2) >> 8);
        body->height_offset += 128;
        body->height_step = -6 - (rand() % 5);
    }
    position->z.w.i = body->origin_z + body->height_offset;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}

/* Creates a black sprite at a random radial offset, saving its origin and a randomized vertical step. */
ObjectNodeHeader *create_radial_height_offset_effect(RadialTargetSpellBody *owner, ObjectPosition *origin,
                                                     s16 height_offset, s16 frame) {
    RadialHeightSpriteBody *body;
    s32 angle;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *node;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = update_height_offset_and_placement;
        body = NODE_BODY(node);
        body->owner = owner;
        body->height_offset = height_offset;
        body->height_step = -6 - (rand() % 5);
        body->origin_x = origin->x.w.i;
        body->origin_y = origin->y.w.i;
        body->origin_z = origin->z.w.i;
        sprite = node->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        sprite->clut = CLUT_ID(DEOHEAL_CLUT_X, EFFECT_PALETTE_ROW_Y);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, &shared_sprite_entries, frame % 16);
        sprite->scale_x = sprite->scale_y = ONE;
        register_node(node, project_sprite_chain);
        position = node->position;
        angle = rand() % ANGLE_FULL_TURN;
        position->x.w.i = body->origin_x + (rsin(angle) * 2 >> 8);
        position->y.w.i = body->origin_y + (rcos(angle) * 2 >> 8);
        position->z.w.i = body->origin_z;
        return node;
    }
    return NULL;
}

/* Projects 16 shaded line segments from scaled points and queues each visible segment with its draw mode. */
s32 queue_shaded_line_segments(RadialTargetSpellBody *unused_0, ObjectPosition *origin, SpriteFrameState *unused_sprite,
                               s16 point_scale, s16 plane_z, s32 *points, u8 intensity, s16 color_phase) {
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    GameWork *work = &g_game_work;
    LINE_G2 *line;
    DR_MODE *mode;
    SVECTOR *start_vertex;
    SVECTOR *end_vertex;
    s32 *start_screen;
    s32 *end_screen;
    s32 *depth_cue;
    s32 *gte_flag;
    s32 color;
    s32 brightness;
    s32 i;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->vertices[0].vz = scratch->vertices[1].vz = plane_z;
    for (i = 15; i >= 0; i--) {
        line = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = line + 1;
        setlen(line, GPU_LINE_G2_LENGTH);
        line->code = GPU_LINE_G2 | GPU_CODE_SEMI_TRANS;
        color = intensity << 16;
        color /= COLOR_CHANNEL_MAX;
        brightness = color;
        color *= shaded_line_color_scale_table[(i + color_phase) % 16];
        line->g0 = intensity;
        line->b0 = line->r0 = color >> 18;
        color = brightness;
        color *= shaded_line_color_scale_table[(i + color_phase + 1) % 16];
        line->g1 = intensity;
        line->b1 = line->r1 = color >> 18;
        scratch->vertices[0].vx = origin->x.w.i + (points[i] * point_scale >> 8);
        scratch->vertices[1].vx = origin->x.w.i + (points[i + 1] * point_scale >> 8);
        scratch->vertices[0].vy = origin->y.w.i + (points[i + 17] * point_scale >> 8);
        scratch->vertices[1].vy = origin->y.w.i + (points[i + 18] * point_scale >> 8);
        start_vertex = &scratch->vertices[0];
        end_vertex = &scratch->vertices[1];
        start_screen = &scratch->screen[0].word;
        end_screen = &scratch->screen[1].word;
        depth_cue = &scratch->depth_cue;
        gte_flag = &scratch->gte_flag;
        scratch->start_depth = RotTransPers(start_vertex, start_screen, depth_cue, gte_flag);
        scratch->end_depth = RotTransPers(end_vertex, end_screen, depth_cue, gte_flag);
        line->x0 = scratch->screen[0].parts.x;
        line->y0 = scratch->screen[0].parts.y;
        line->x1 = scratch->screen[1].parts.x;
        line->y1 = scratch->screen[1].parts.y;
        scratch->ot_index = (scratch->start_depth + scratch->end_depth) / 2;
        if (scratch->ot_index < GPU_ORDER_DEPTH_COUNT) {
            addPrim(&scratch->ordering_table[scratch->ot_index], line);
            mode = work->draw_buffer->packetCursor;
            work->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }
    return 0;
}

/* Builds a circle lookup table and draws up to eight shaded rings at the saved height offsets. */
s32 queue_height_offset_rings(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 circle[DEOHEAL_CIRCLE_COORDINATE_COUNT];
    s32 *points = circle;
    s32 ring_count;
    s32 i;

    for (i = RING_SEGMENT_COUNT; i >= 0; i--) {
        circle[i] = rsin((i % RING_SEGMENT_COUNT) << 8) >> 4;
        circle[i + 17] = rcos((i % RING_SEGMENT_COUNT) << 8) >> 4;
    }
    ring_count = body->phase_ticks >> 2 > DEOHEAL_RING_COUNT ? DEOHEAL_RING_COUNT : body->phase_ticks >> 2;
    for (i = 0; i < ring_count; i++) {
        s16 radius = (rsin(((body->timer - i) % 16) << 9) >> 9) + 32;

        rcos(i << 9);
        queue_shaded_line_segments(body, position, sprite, radius, position->z.w.i - body->ring_heights[i], points,
                                   COLOR_CHANNEL_MAX, i * 2);
    }
    return 0;
}

/* Builds a circle lookup table and draws eight shaded rings with phase-dependent radii and saved
   height offsets. */
s32 queue_phase_shifted_rings(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 circle[DEOHEAL_CIRCLE_COORDINATE_COUNT];
    s32 *points = circle;
    s32 i;

    for (i = RING_SEGMENT_COUNT; i >= 0; i--) {
        circle[i] = rsin((i % RING_SEGMENT_COUNT) << 8) >> 4;
        circle[i + 17] = rcos((i % RING_SEGMENT_COUNT) << 8) >> 4;
    }
    for (i = 0; i < DEOHEAL_RING_COUNT; i++) {
        s16 radius = (rsin(((body->timer - i) % 16) << 9) >> 9) + 32;

        rcos(i << 10);
        queue_shaded_line_segments(body, position, sprite, radius, position->z.w.i - body->ring_heights[i], points,
                                   COLOR_CHANNEL_MAX, i * 2);
    }
    return 0;
}

/* Draws the remaining shaded rings after the current segment index using phase-dependent radii and
   height offsets. */
s32 draw_remaining_shaded_rings(RadialTargetSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 circle[DEOHEAL_CIRCLE_COORDINATE_COUNT];
    s32 *points = circle;
    s32 i;

    for (i = RING_SEGMENT_COUNT; i >= 0; i--) {
        circle[i] = rsin((i % RING_SEGMENT_COUNT) << 8) >> 4;
        circle[i + 17] = rcos((i % RING_SEGMENT_COUNT) << 8) >> 4;
    }
    for (i = (effect->phase_ticks >> 2) + 1; i < DEOHEAL_RING_COUNT; i++) {
        s16 radius = (rsin(((effect->timer - i) % 16) << 9) >> 9) + 32;

        rcos(i << 9);
        queue_shaded_line_segments(effect, position, sprite, radius, position->z.w.i - effect->ring_heights[i], points,
                                   COLOR_CHANNEL_MAX, i * 2);
    }
    return 0;
}

/* spell.phase of the spell. */
enum RadialTargetSpellPhase {
    RADIAL_TARGET_BEGIN = 0,
    RADIAL_TARGET_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    RADIAL_TARGET_FLY = 2, /* fly to the target */
    RADIAL_TARGET_ARRIVE = 3, /* wait eight ticks, then create the rings and ten sprites */
    RADIAL_TARGET_BRIGHTEN = 4, /* brighten them for 32 ticks */
    RADIAL_TARGET_HOLD = 5, /* hold them for 32 ticks */
    RADIAL_TARGET_DIM = 6, /* darken them for 32 ticks, then try to restore the target's HP */
    RADIAL_TARGET_WAIT_PARTS = 7, /* wait until no part is left, then remove */
    RADIAL_TARGET_FLY_ASTRAY = 8, /* without a target, fly ahead */
    RADIAL_TARGET_WAIT_ASTRAY = 9, /* wait eight ticks, then go to the end */
};

/*
 * Dispatches effect states 4 and 5 to their ring builders and state 6, the fade-out phase, to the
 * remaining-ring drawer; other states do nothing, and the result is always zero.
 */
s32 draw_radial_target_rings(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    switch (body->spell.phase) {
    case RADIAL_TARGET_BEGIN:
    case RADIAL_TARGET_AT_CASTER:
    case RADIAL_TARGET_FLY:
    case RADIAL_TARGET_ARRIVE:
    case RADIAL_TARGET_WAIT_PARTS:
    default:
        break;
    case RADIAL_TARGET_BRIGHTEN:
        queue_height_offset_rings(body, position, sprite);
        break;
    case RADIAL_TARGET_HOLD:
        queue_phase_shifted_rings(body, position, sprite);
        break;
    case RADIAL_TARGET_DIM:
        draw_remaining_shaded_rings(body, position, sprite);
        break;
    }
    return 0;
}

#define SET_DEOHEAL_DURATION(ticks, delta, axis) { \
    (ticks) = (delta).vx; \
    for ((axis) = 1; (axis) < 3; (axis)++) { \
        if ((&(delta).vx)[(axis)] > (ticks)) { \
            (ticks) = (&(delta).vx)[(axis)]; \
        } \
    } \
    (ticks) >>= 5; \
    if ((ticks) == 0) { \
        (ticks) = 1; \
    } \
}

/* Runs a healing spell: it flies from the caster to the target, forms rings there and restores HP; with no target it
 * just flies ahead. */
void update_deoheal_spell(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ReachableTileWork flight_work;
    s16 end_tile_y;
    ActorRecord *caster;
    ObjectNodeHeader *caster_node;
    s32 raised_z;
    ObjectPosition *source_position;
    s32 index;
    s32 ring_height;
    s16 terrain_height;
    s32 target_x;
    s32 target_y;
    s16 tile_x;
    s16 tile_y;
    s16 final_x;
    ObjectPosition *destination;

    caster = body->spell.caster;
    for (index = DEOHEAL_LAST_RING; index >= 0; index--) {
        body->ring_heights[index] += body->ring_height_step;
        body->ring_heights[index] %= 128;
    }

    body->timer++;
    body->phase_ticks++;

    switch (body->spell.phase) {
    case RADIAL_TARGET_BEGIN:
        body->timer = 0;
        body->phase_ticks = 0;
        body->ring_height_step = 4;
        body->spell.phase++;
        for (index = DEOHEAL_LAST_RING; index >= 0; index--) {
            body->ring_heights[index] = 0;
        }
        for (index = 9; index >= 0; index--) {
            body->effects[index] = NULL;
        }
        write_fixed_palette_pixels();
        body->direction = FACING_DIRECTION(caster->creature.facing);
        sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case RADIAL_TARGET_AT_CASTER:
        caster_node = NODE_HEADER(caster);
        if (get_sprite_attachment_offset(caster_node->sprite->source, caster_node->sprite, &flight_work.offset, 0) ==
                NULL &&
            !(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }

        source_position = caster_node->position;
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += flight_work.offset.vx;
            position->y.w.i += flight_work.offset.vy;
            position->z.w.i += flight_work.offset.vz;
        } else {
            position->z.w.i -= 64;
        }

        if (!(body->ring_draw_flags & DEOHEAL_RING_DRAW_REQUESTED)) {
            register_node(NODE_HEADER(body), draw_radial_target_rings);
            body->ring_draw_flags |= DEOHEAL_RING_DRAW_REQUESTED;
        }
        if (!(*body->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        index = 0;
        if (caster->creature.target != NULL) {
            destination = NODE_HEADER(caster->creature.target)->position;

            flight_work.offset.vx = abs(destination->x.w.i - position->x.w.i);
            flight_work.offset.vy = abs(destination->y.w.i - position->y.w.i);
            if (caster->creature.target->creature.state_flags & ACTOR_HOVERING) {
                raised_z = position->z.w.i - 16;
                flight_work.offset.vz = abs(destination->z.w.i - raised_z);
            } else {
                flight_work.offset.vz = abs(destination->z.w.i - position->z.w.i);
            }
            SET_DEOHEAL_DURATION(body->duration, flight_work.offset, index);

            position->velocity_x.w.i =
                (destination->x.w.i - position->x.w.i) / body->duration;
            position->velocity_y.w.i =
                (destination->y.w.i - position->y.w.i) / body->duration;
            if (caster->creature.target->creature.state_flags & ACTOR_HOVERING) {
                s32 start_z;
                start_z = position->z.w.i;
                start_z -= 16;
                position->velocity_z.w.i =
                    (destination->z.w.i - start_z) / body->duration;
            } else {
                position->velocity_z.w.i =
                    (destination->z.w.i - position->z.w.i) /
                    body->duration;
            }
            body->spell.phase++;
        } else {
            tile_x = caster_node->sprite->tile_x;
            tile_y = caster_node->sprite->tile_y;
            final_x = tile_x;
            end_tile_y = tile_y;

            while (index < SPELL_ASTRAY_TILE_LIMIT) {
                if (is_next_tile_blocked_or_without_floor(tile_origin(tile_x), tile_origin(tile_y),
                                                          caster->creature.ground_height,
                                                          body->direction << DIRECTION_SHIFT) != 0) {
                    break;
                }
                terrain_height = sample_terrain_surface_height(tile_center(tile_x + dir_step_x[body->direction]),
                                                               tile_center(tile_y + dir_step_y[body->direction]),
                                                               caster->creature.ground_height - HEIGHT_STEP);
                if (terrain_height > TERRAIN_NO_FLOOR ||
                    (s16)(terrain_height - caster->creature.ground_height) < -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }
                tile_x += dir_step_x[body->direction];
                tile_y += dir_step_y[body->direction];
                final_x = tile_x;
                end_tile_y = tile_y;
                index++;
            }

            destination = &flight_work.destination;
            target_x = (final_x << TILE_SHIFT) + ((dir_step_x[body->direction] + 1) << 5);
            destination->x.w.i = target_x;
            target_y = (end_tile_y << TILE_SHIFT) + ((dir_step_y[body->direction] + 1) << 5);
            destination->y.w.i = target_y;
            destination->z.w.i = position->z.w.i + 32;
            flight_work.offset.vx = abs(destination->x.w.i - position->x.w.i);
            flight_work.offset.vy = abs(destination->y.w.i - position->y.w.i);
            flight_work.offset.vz = abs(destination->z.w.i - position->z.w.i);

            SET_DEOHEAL_DURATION(body->duration, flight_work.offset, index);
            position->velocity_x.v = (destination->x.v - position->x.v) / body->duration;
            position->velocity_y.v = (destination->y.v - position->y.v) / body->duration;
            position->velocity_z.v = (destination->z.v - position->z.v) / body->duration;
            body->spell.phase = RADIAL_TARGET_FLY_ASTRAY;
        }
        body->timer = 0;
        body->phase_ticks = 0;
        break;

    case RADIAL_TARGET_FLY:
        position->x.w.i += position->velocity_x.w.i;
        position->y.w.i += position->velocity_y.w.i;
        position->z.w.i += position->velocity_z.w.i;
        create_owner_counter_sprite_effect(body, position);
        if (body->timer < body->duration) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        body->timer = 0;
        body->phase_ticks = 0;
        body->spell.phase++;
        break;

    case RADIAL_TARGET_ARRIVE:
        if (body->timer < 8) {
            break;
        }
        body->timer = 0;
        body->phase_ticks = 0;
        body->spell.phase++;
        destination = NODE_HEADER(caster->creature.target)->position;
        position->x.w.i = destination->x.w.i;
        position->y.w.i = destination->y.w.i;
        if (caster->creature.target->creature.state_flags & ACTOR_HOVERING) {
            position->z.w.i = destination->z.w.i + 16;
        } else {
            position->z.w.i = destination->z.w.i;
        }

        index = DEOHEAL_LAST_RING;
        ring_height = 16;
        for (; index > 0; index--) {
            body->ring_heights[index] = ring_height;
            ring_height += 16;
        }
        body->ring_heights[0] = 0;

        for (index = 9; index >= 0; index--) {
            body->effects[index] = create_radial_height_offset_effect(body, position, -index * 25, index);
        }
        body->child_updates = 0;
        return;

    case RADIAL_TARGET_BRIGHTEN:
        for (index = 9; index >= 0; index--) {
            body->effects[index]->sprite->color.word += 0x40404;
        }
        if (body->phase_ticks < 32) {
            break;
        }
        body->phase_ticks = 0;
        body->spell.phase++;
        break;

    case RADIAL_TARGET_HOLD:
        if (body->phase_ticks < 32) {
            break;
        }
        body->phase_ticks = 0;
        body->spell.phase++;
        break;

    case RADIAL_TARGET_DIM: {
        ObjectNodeHeader *cleanup_effect;

        for (index = 9; index >= 0; index--) {
            body->effects[index]->sprite->color.word -= 0x40404;
        }
        if (body->phase_ticks < 32) {
            break;
        }
        apply_random_wind_hp_gain(caster->creature.target, body->spell.variant, caster);
        index = 9;
        body->phase_ticks = 0;
        body->spell.phase++;
        do {
            cleanup_effect = body->effects[index];
            if (cleanup_effect != NULL) {
                cleanup_effect->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                body->effects[index] = NULL;
            }
            index--;
        } while (index >= 0);
        body->child_updates = 0;
        return;
    }

    case RADIAL_TARGET_WAIT_PARTS:
        if (body->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(body);
        break;

    case RADIAL_TARGET_FLY_ASTRAY:
        position->x.w.i += position->velocity_x.w.i;
        position->y.w.i += position->velocity_y.w.i;
        position->z.w.i += position->velocity_z.w.i;
        create_owner_counter_sprite_effect(body, position);
        if (body->timer < body->duration) {
            break;
        }
        body->timer = 0;
        body->phase_ticks = 0;
        body->spell.phase++;
        break;

    case RADIAL_TARGET_WAIT_ASTRAY:
        if (body->timer < 8) {
            break;
        }
        body->spell.phase = RADIAL_TARGET_WAIT_PARTS;
        body->timer = 0;
        body->phase_ticks = 0;
    }
    body->child_updates = 0;
}
