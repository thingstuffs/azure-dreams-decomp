#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/level/tile_flags.h"
#include "sdk/libgpu_packets.h"
#include "shared/audio_commands.h"
/* Moving radial effects, their line geometry, and timed brightness changes. */
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh/follow_brighten.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/actor.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/system.h"

void (*const dungeon_ovl_18d0850_entry)(RadialTargetSpellBody *state_arg, ObjectPosition *motion_arg, SpriteFrameState *draw_info) = update_radial_effect_toward_target;

/* Adds a random actor value delta with an optional quarter bonus, clamps it, displays a popup, and
   applies it. */
void apply_random_actor_value_gain(ActorRecord *entity, s32 value_id, ActorRecord *source) {
    if (try_trigger_target_record_effect(entity, 4, source) == 0) {
        s32 base_gain;
        s16 bonus;
        s32 gain;

        base_gain = get_random_scaled_value(value_id & 0xFF) + 8;
        bonus = entity->hp & 4;
        gain = base_gain;
        if (bonus) {
            bonus = (s16)base_gain >> 2;
            gain = base_gain + bonus;
        }
        entity->hp_delta += gain;
        cap_pending_actor_value_delta(entity);
        base_gain = POPUP_FLASHING | 4;
        create_actor_value_popup(base_gain, entity, entity->hp_delta, 1);
        apply_clamped_actor_value_delta(entity);
    }
}

/* Writes single pixels at VRAM coordinates (832, 256) and (832, 384), then waits for drawing to finish. */
void write_fixed_palette_pixels(void) {
    RECT rect;
    u16 pixel;

    pixel = 0;
    rect.x = 0x340;
    rect.y = 0x100;
    rect.w = 1;
    rect.h = 1;
    LoadImage(&rect, &pixel);

    pixel = 0xFC00;
    rect.x = 0x340;
    rect.y = 0x180;
    rect.w = 1;
    rect.h = 1;
    LoadImage(&rect, &pixel);

    DrawSync(0);
}

/*
 * Increments the parent counter, advances sprite animation, and flags the owner for removal when
 * animation flags 0x6000 are set.
 */
void advance_owner_effect_counter(OwnerCounterSpriteBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    effect->owner->child_updates++;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a gray sprite at the supplied coordinates and links its update counter to the owner. */
ObjectNodeHeader *create_owner_counter_sprite_effect(RadialTargetSpellBody *owner, ObjectPosition *origin) {
    ObjectNodeHeader *obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    OwnerCounterSpriteBody *effect;
    SpriteFrameState *sub;
    ObjectPosition *vec;
    ObjectNodeHeader *result;

    if (obj != 0) {
        obj->update_callback = advance_owner_effect_counter;
        sub = obj->sprite;
        effect = NODE_BODY(obj);
        effect->owner = owner;
        sub->color.c.r = sub->color.c.g = sub->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sub, shared_sprite_entries, 0);

        sub->scale_x = sub->scale_y = ONE;
        sub->clut = CLUT_ID(144, 504);
        sub->flags |= SPRITE_OWN_CLUT;
        register_node(obj, project_sprite_chain);

        vec = obj->position;
        vec->x.w.i = origin->x.w.i;
        vec->y.w.i = origin->y.w.i;
        vec->z.w.i = origin->z.w.i;

        result = obj;
        return result;
    } else {
        result = 0;
        return result;
    }
}

/* Steps a sprite's height, resets its radial position at the height limit, and restarts its completed
   animation. */
void advance_height_offset_and_placement(RadialHeightSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 angle;
    s16 height_offset;

    body->owner->child_updates++;
    height_offset = body->height_offset + body->height_step;
    body->height_offset = height_offset;
    if (height_offset < -0x80) {
        angle = rand() % 0x1000;
        position->x.w.i = body->origin_x + ((rsin(angle) * 2) >> 8);
        position->y.w.i = body->origin_y + ((rcos(angle) * 2) >> 8);
        body->height_offset += 0x80;
        body->height_step = -6 - (rand() % 5);
    }
    position->z.w.i = body->origin_z + body->height_offset;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}

/* Creates a black sprite at a random radial offset, saving its origin and a randomized vertical step. */
ObjectNodeHeader *create_radial_height_offset_effect(RadialTargetSpellBody *owner, ObjectPosition *origin, s16 motion, s16 frame) {
    RadialHeightSpriteBody *state;
    s32 angle;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *node;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        node->update_callback = advance_height_offset_and_placement;
        state = NODE_BODY(node);
        state->owner = owner;
        state->height_offset = motion;
        state->height_step = -6 - (rand() % 5);
        state->origin_x = origin->x.w.i;
        state->origin_y = origin->y.w.i;
        state->origin_z = origin->z.w.i;
        sprite = node->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        sprite->clut = CLUT_ID(144, 504);
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, &shared_sprite_entries, frame % 16);
        sprite->scale_x = sprite->scale_y = ONE;
        register_node(node, project_sprite_chain);
        position = node->position;
        angle = rand() % 0x1000;
        position->x.w.i = state->origin_x + (rsin(angle) * 2 >> 8);
        position->y.w.i = state->origin_y + (rcos(angle) * 2 >> 8);
        position->z.w.i = state->origin_z;
        return node;
    }
    return NULL;
}

/* Projects 16 shaded line segments from scaled points and queues each visible segment with its draw mode. */
s32 queue_shaded_line_segments(RadialTargetSpellBody *unused_0, ObjectPosition *origin, SpriteFrameState *unused_sprite, s16 point_scale, s16 plane_z, s32 *points, u8 intensity, s16 color_phase)
{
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
        setlen(line, 4);
        line->code = 0x52;
        color = intensity << 16;
        color /= 255;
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
        if (scratch->ot_index < 0x1E0) {
            addPrim(&scratch->ordering_table[scratch->ot_index], line);
            mode = work->draw_buffer->packetCursor;
            work->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, 0, GetTPage(0, 1, 0, 0), 0);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }
    return 0;
}

/* Builds a circle lookup table and draws up to eight shaded rings at the saved height offsets. */
s32 queue_height_offset_rings(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 circle[34];
    s32 *points = circle;
    s32 ring_count;
    s32 i;

    for (i = 16; i >= 0; i--) {
        circle[i] = rsin((i % 16) << 8) >> 4;
        circle[i + 17] = rcos((i % 16) << 8) >> 4;
    }
    ring_count = body->timer2 >> 2 > 8 ? 8 : body->timer2 >> 2;
    for (i = 0; i < ring_count; i++) {
        s16 radius = (rsin(((body->timer - i) % 16) << 9) >> 9) + 0x20;

        rcos(i << 9);
        queue_shaded_line_segments(body, position, sprite, radius, position->z.w.i - body->ring_heights[i], points,
                                   0xFF, i * 2);
    }
    return 0;
}

/* Builds a circle lookup table and draws eight shaded rings with phase-dependent radii and saved
   height offsets. */
s32 queue_phase_shifted_rings(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 circle[34];
    s32 *points = circle;
    s32 i;

    for (i = 16; i >= 0; i--) {
        circle[i] = rsin((i % 16) << 8) >> 4;
        circle[i + 17] = rcos((i % 16) << 8) >> 4;
    }
    for (i = 0; i < 8; i++) {
        s16 radius = (rsin(((body->timer - i) % 16) << 9) >> 9) + 0x20;

        rcos(i << 10);
        queue_shaded_line_segments(body, position, sprite, radius, position->z.w.i - body->ring_heights[i], points,
                                   0xFF, i * 2);
    }
    return 0;
}

/* Draws the remaining shaded rings after the current segment index using phase-dependent radii and
   height offsets. */
s32 draw_remaining_shaded_rings(RadialTargetSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 circle[34];
    s32 *points = circle;
    s32 i;

    for (i = 16; i >= 0; i--) {
        circle[i] = rsin((i % 16) << 8) >> 4;
        circle[i + 17] = rcos((i % 16) << 8) >> 4;
    }
    for (i = (effect->timer2 >> 2) + 1; i < 8; i++) {
        s16 radius = (rsin(((effect->timer - i) % 16) << 9) >> 9) + 0x20;

        rcos(i << 9);
        queue_shaded_line_segments(effect, position, sprite, radius, position->z.w.i - effect->ring_heights[i], points,
                                   0xFF, i * 2);
    }
    return 0;
}

/*
 * Dispatches effect states 4 and 5 to their ring builders and state 6, the fade-out phase, to the
 * remaining-ring drawer; other states do nothing, and the result is always zero.
 */
s32 dispatch_effect_state_handler(RadialTargetSpellBody *state_ptr, ObjectPosition *position, SpriteFrameState *sprite)
{
    switch (state_ptr->spell.phase) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 7:
    default:
        break;
    case 4:
        queue_height_offset_rings(state_ptr, position, sprite);
        break;
    case 5:
        queue_phase_shifted_rings(state_ptr, position, sprite);
        break;
    case 6:
        draw_remaining_shaded_rings(state_ptr, position, sprite);
        break;
    }
    return 0;
}

/* spell.phase of the spell. */
enum RadialTargetSpellPhase {
    RADIAL_TARGET_BEGIN = 0, /* set up */
    RADIAL_TARGET_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    RADIAL_TARGET_FLY = 2, /* fly to the target */
    RADIAL_TARGET_ARRIVE = 3, /* wait eight ticks, then create the ten rings */
    RADIAL_TARGET_BRIGHTEN = 4, /* brighten them for 32 ticks */
    RADIAL_TARGET_HOLD = 5, /* hold them for 32 ticks */
    RADIAL_TARGET_DIM = 6, /* darken them for 32 ticks, then raise a value of the target */
    RADIAL_TARGET_WAIT_PARTS = 7, /* wait until no part is left, then remove */
    RADIAL_TARGET_FLY_ASTRAY = 8, /* without a target, fly ahead */
    RADIAL_TARGET_WAIT_ASTRAY = 9, /* wait eight ticks, then go to the end */
};

/* Moves toward an actor or terrain target, brightens and fades linked radial effects, then removes them. */
void update_radial_effect_toward_target(RadialTargetSpellBody *state_arg, ObjectPosition *motion, SpriteFrameState *draw_info)
{
    FollowTargetWork work;
    s16 saved_y;
    ActorRecord *entity;
    ObjectNodeHeader *header;
    s32 raised_z;
    /* Position and direction entries occupy this register at different times. */
    void *binding;
    ObjectPosition *source_position;
    s16 *step_x;
    s32 index;
    s32 next_state;
    s32 angle;
    s16 terrain_height;
    s32 target_x;
    s32 target_y;
    /* The terrain probe height and the address of the local target share this temporary. */
    s32 target;
    ObjectPosition *destination;
    s16 tile_x;
    s16 tile_y;
    s16 final_x;
    ObjectPosition *cleanup_base;

    entity = state_arg->spell.caster;
    for (index = 7; index >= 0; index--) {
        state_arg->ring_heights[index] += state_arg->angleStep;
        state_arg->ring_heights[index] %= 128;
    }

    state_arg->timer++;
    state_arg->timer2++;

    switch (state_arg->spell.phase) {
    case RADIAL_TARGET_BEGIN:
        state_arg->timer = 0;
        state_arg->timer2 = 0;
        state_arg->angleStep = 4;
        state_arg->spell.phase++;
        for (index = 7; index >= 0; index--) {
            state_arg->ring_heights[index] = 0;
        }
        for (index = 9; index >= 0; index--) {
            state_arg->effects[index] = 0;
        }
        write_fixed_palette_pixels();
        state_arg->direction = FACING_DIRECTION(entity->facing);
        draw_info->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case RADIAL_TARGET_AT_CASTER:
        header = NODE_HEADER(entity);
        if (resolve_record_orientation_or_fallback(header->sprite->source, header->sprite, &work.distance, 0) == 0
            && !(header->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }

        binding = header->position;
        source_position = binding;
        motion->x.w.i = source_position->x.w.i;
        motion->y.w.i = source_position->y.w.i;
        motion->z.w.i = source_position->z.w.i;
        if (!(header->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += work.distance.vx;
            motion->y.w.i += work.distance.vy;
            motion->z.w.i += work.distance.vz;
        } else {
            motion->z.w.i -= 64;
        }

        if (!(state_arg->flags & 1)) {
            register_node(NODE_HEADER(state_arg), dispatch_effect_state_handler);
            state_arg->flags |= 1;
        }
        if (!(*state_arg->spell.context & 0x80)) {
            break;
        }

        index = 0;
        if (entity->target != 0) {
            cleanup_base = NODE_HEADER(entity->target)->position;

            work.distance.vx = abs(cleanup_base->x.w.i - motion->x.w.i);
            work.distance.vy = abs(cleanup_base->y.w.i - motion->y.w.i);
            if (entity->target->flags1C & ACTOR_HOVERING) {
                raised_z = motion->z.w.i - 16;
                work.distance.vz = abs(cleanup_base->z.w.i - raised_z);
            } else {
                work.distance.vz = abs(cleanup_base->z.w.i - motion->z.w.i);
            }
            state_arg->duration = work.distance.vx;
            for (index = 1; index < 3; index++) {
                if ((&work.distance.vx)[index] > state_arg->duration) {
                    state_arg->duration = (&work.distance.vx)[index];
                }
            }
            state_arg->duration >>= 5;
            if (state_arg->duration == 0) {
                state_arg->duration = 1;
            }

            motion->velocity_x.w.i =
                (cleanup_base->x.w.i - motion->x.w.i) / state_arg->duration;
            motion->velocity_y.w.i =
                (cleanup_base->y.w.i - motion->y.w.i) / state_arg->duration;
            if (entity->target->flags1C & ACTOR_HOVERING) {
                s32 coord;
                coord = motion->z.w.i;
                coord -= 16;
                motion->velocity_z.w.i =
                    (cleanup_base->z.w.i - coord) / state_arg->duration;
            } else {
                motion->velocity_z.w.i =
                    (cleanup_base->z.w.i - motion->z.w.i) /
                    state_arg->duration;
            }
            next_state = (u16)state_arg->spell.phase + 1;
            goto reset_state;
        }

        tile_x = header->sprite->tile_x;
        tile_y = header->sprite->tile_y;
        final_x = tile_x;
        saved_y = tile_y;

        while (index < 8) {
            if (check_layer_offset_height(tile_origin(tile_x), tile_origin(tile_y), entity->ground_height,
                    state_arg->direction << DIRECTION_SHIFT) != 0) {
                break;
            }
            binding = &dir_step_x[state_arg->direction];
            step_x = binding;
            target = (u16)entity->ground_height;
            target -= 32;
            target <<= 16;
            target >>= 16;
            terrain_height = sample_terrain_surface_height(tile_center(tile_x + *step_x),
                tile_center(tile_y + dir_step_y[state_arg->direction]),
                target);
            if (terrain_height > TERRAIN_NO_FLOOR ||
                (s16)(terrain_height - entity->ground_height) < -63) {
                break;
            }
            tile_x += dir_step_x[state_arg->direction];
            tile_y += dir_step_y[state_arg->direction];
            final_x = tile_x;
            saved_y = tile_y;
            index++;
        }

        target = (s32)(&work.target);
        target_x = (final_x << TILE_SHIFT) + ((dir_step_x[state_arg->direction] + 1) << 5);
        ((ObjectPosition *)target)->x.w.i = target_x;
        target_y = (saved_y << TILE_SHIFT) + ((dir_step_y[state_arg->direction] + 1) << 5);
        destination = (ObjectPosition *)target;
        destination->y.w.i = target_y;
        destination->z.w.i = motion->z.w.i + 32;
        work.distance.vx = abs(destination->x.w.i - motion->x.w.i);
        work.distance.vy = abs(destination->y.w.i - motion->y.w.i);
        work.distance.vz = abs(destination->z.w.i - motion->z.w.i);

        state_arg->duration = work.distance.vx;
        for (index = 1; index < 3; index++) {
            if ((&work.distance.vx)[index] > state_arg->duration) {
                state_arg->duration = (&work.distance.vx)[index];
            }
        }
        state_arg->duration >>= 5;
        if (state_arg->duration == 0) {
            state_arg->duration = 1;
        }
        motion->velocity_x.v = (destination->x.v - motion->x.v) / state_arg->duration;
        motion->velocity_y.v = (destination->y.v - motion->y.v) / state_arg->duration;
        motion->velocity_z.v = (destination->z.v - motion->z.v) / state_arg->duration;
        state_arg->spell.phase = RADIAL_TARGET_FLY_ASTRAY;
        state_arg->timer = 0;
        state_arg->timer2 = 0;
        break;

    case RADIAL_TARGET_FLY:
        motion->x.w.i += motion->velocity_x.w.i;
        motion->y.w.i += motion->velocity_y.w.i;
        motion->z.w.i += motion->velocity_z.w.i;
        create_owner_counter_sprite_effect(state_arg, motion);
        if (state_arg->timer < state_arg->duration) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        state_arg->timer = 0;
        state_arg->timer2 = 0;
        state_arg->spell.phase++;
        break;

    case RADIAL_TARGET_ARRIVE:
        if (state_arg->timer < 8) {
            break;
        }
        state_arg->timer = 0;
        state_arg->timer2 = 0;
        state_arg->spell.phase++;
        cleanup_base = NODE_HEADER(entity->target)->position;
        motion->x.w.i = cleanup_base->x.w.i;
        motion->y.w.i = cleanup_base->y.w.i;
        if (entity->target->flags1C & ACTOR_HOVERING) {
            motion->z.w.i = cleanup_base->z.w.i + 16;
        } else {
            motion->z.w.i = cleanup_base->z.w.i;
        }

        index = 7;
        angle = 16;
        for (; index > 0; index--) {
            state_arg->ring_heights[index] = angle;
            angle += 16;
        }
        state_arg->ring_heights[0] = 0;

        for (index = 9; index >= 0; index--) {
            state_arg->effects[index] = create_radial_height_offset_effect(state_arg, motion, -index * 25, index);
        }
        state_arg->child_updates = 0;
        return;

    case RADIAL_TARGET_BRIGHTEN:
        for (index = 9; index >= 0; index--) {
            state_arg->effects[index]->sprite->color.word += 0x40404;
        }
        if (state_arg->timer2 < 32) {
            break;
        }
        state_arg->timer2 = 0;
        state_arg->spell.phase++;
        break;

    case RADIAL_TARGET_HOLD:
        if (state_arg->timer2 < 32) {
            break;
        }
        state_arg->timer2 = 0;
        state_arg->spell.phase++;
        break;

    case RADIAL_TARGET_DIM:
    {
        ObjectNodeHeader *cleanup_effect;
        s32 cleanup_flags;
        s32 global_flags;

        for (index = 9; index >= 0; index--) {
            state_arg->effects[index]->sprite->color.word -= 0x40404;
        }
        if (state_arg->timer2 < 32) {
            break;
        }
        apply_random_actor_value_gain(entity->target, state_arg->spell.variant, entity);
        index = 9;
        /* BYTES: The shared flag word of the object flag block is reached through the page base; naming it as the flag block member changes the compiled unit. */
        cleanup_base = (void *)0x80080000;
        state_arg->timer2 = 0;
        state_arg->spell.phase++;
        do {
            cleanup_effect = state_arg->effects[index];
            if (cleanup_effect != 0) {
                cleanup_flags = cleanup_effect->flags;
                global_flags = *(s32 *)((u8 *)cleanup_base + 0x14A0);
                cleanup_flags |= NODE_REMOVE;
                global_flags |= 0x8000;
                cleanup_effect->flags = cleanup_flags;
                *(s32 *)((u8 *)cleanup_base + 0x14A0) = global_flags;
                state_arg->effects[index] = 0;
            }
            index--;
        } while (index >= 0);
        state_arg->child_updates = 0;
        return;
    }

    case RADIAL_TARGET_WAIT_PARTS:
        if (state_arg->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(state_arg);
        break;

    case RADIAL_TARGET_FLY_ASTRAY:
        motion->x.w.i += motion->velocity_x.w.i;
        motion->y.w.i += motion->velocity_y.w.i;
        motion->z.w.i += motion->velocity_z.w.i;
        create_owner_counter_sprite_effect(state_arg, motion);
        if (state_arg->timer < state_arg->duration) {
            break;
        }
        state_arg->timer = 0;
        state_arg->timer2 = 0;
        state_arg->spell.phase++;
        break;

    case RADIAL_TARGET_WAIT_ASTRAY:
        if (state_arg->timer < 8) {
            break;
        }
        next_state = RADIAL_TARGET_WAIT_PARTS;
reset_state:
        state_arg->spell.phase = next_state;
        state_arg->timer = 0;
        state_arg->timer2 = 0;

    }
    state_arg->child_updates = 0;
}
