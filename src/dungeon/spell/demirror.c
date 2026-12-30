#include "shared/actor_status_ids.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect.h"
#include "dungeon/data.h"
#include "shared/object_node_flags.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/dungeon_height_query.h"
#include "sdk/libc.h"
#include "shared/audio_commands.h"
/* Targeted moving effects, radial color animation, shaded lines, and fragment creation. */
#include "shared/object_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/spell/demirror.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/actor/status.h"
#include "dungeon.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "slus.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "slus/animation_tick_data.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "town/line_packets.h"
#include "shared/dungeon_moving_views.h"
#include "shared/sprite_source.h"
#include "sdk/libgte_matrix.h"
#include "shared/object_links.h"
#include "dungeon/level/terrain_surface_height_api.h"

extern s32 ratan2(s32, s32);

/* The module entry occupies the
 * first read-only word. The aligned switch
 * table follows, before the code. */
void (*const demirror_entry)(RadialSequenceBody *, ObjectPosition *, SpriteFrameState *) = update_demirror_spell;

/* RadialSequenceBody.draw_flags records sprite registration. */
#define DEMIRROR_DRAW_REGISTERED 4 /* Keep the released projectile from registering its draw callback twice */

/* Runs a Water Mirror ball: it flies from the caster and, at the target, forms a ring and then tries to give Water
 * Mirror. A ball that misses fades out. */
void update_demirror_spell(RadialSequenceBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *owner;
    ObjectNodeHeader *owner_base;
    ObjectPosition *owner_motion;
    ActorRecord *target_object;
    ActorRecord *target_actor;
    s32 phase_or_tile;
    u16 facing;
    SVECTOR attachment_offset;
    GpuRectBuffer texture_rect;
    s32 x_velocity;
    s32 y_velocity;
    s32 probe_height;
    s32 sprite_height;
    s32 bob_offset;
    s16 tiles_left;
    s32 collision;

    owner = effect->spell.caster;
    phase_or_tile = effect->spell.phase;
    owner_base = NODE_HEADER(owner);
    owner_motion = owner_base->position;
    switch (phase_or_tile) {
    case BLOCKABLE_SPELL_BEGIN:
        texture_rect.words[0] = RECT_WORD(832, 256);
        texture_rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(radial_sequence_ellipse_parameters, &texture_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);

        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = 0x555;
        sprite->source = radial_sequence_sprite_commands;
        radial_ring_active_effect_count[0] = 0;
        radial_emitter_ring_ready_flag = 0;
        radial_glow_quad_count = 0;
        radial_effect_colors.word = 0;
        facing = owner->creature.facing;
        radial_effect_secondary_color.word = 0;
        effect->direction = FACING_DIRECTION(facing);
        effect->spell.phase++;

    /* fallthrough */
    case BLOCKABLE_SPELL_AIM:
        if (get_sprite_attachment_vector(
                owner_base->sprite->source,
                owner_base->sprite, &attachment_offset, 0) == NULL) {
            if ((owner_base->sprite->flags & SPRITE_OFFSCREEN) == 0) {
                break;
            }
        }

        position->x.w.i = owner_motion->x.w.i;
        position->y.w.i = owner_motion->y.w.i;
        if (owner_base->sprite->flags & SPRITE_OFFSCREEN) {
            position->z.w.i = owner_motion->z.w.i - 64;
            effect->height.w.i = position->z.w.i;
        } else {
            position->z.w.i = owner_motion->z.w.i + attachment_offset.vz;
            effect->height.w.i = position->z.w.i;
        }

        if ((*effect->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }
        if ((effect->draw_flags & DEMIRROR_DRAW_REGISTERED) == 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->draw_flags |= DEMIRROR_DRAW_REGISTERED;
        }

        if (owner->creature.target != NULL) {
            u8 target_kind;
            u8 tile_x;
            u8 tile_y;
            s32 target_tile;
            s32 tile_distance;
            ObjectPosition *target_position;
            SpriteFrameState *owner_sprite;

            target_position = NODE_HEADER(owner->creature.target)->position;
            effect->target_x = target_position->x.w.i;
            effect->target_y = target_position->y.w.i;

            target_actor = owner->creature.target;
            target_kind = target_actor->creature.species;
            effect->target_z =
                target_position->z.w.i - entity_height_offsets[target_kind];
            owner_sprite = NODE_HEADER(owner)->sprite;
            tile_x = owner_sprite->tile_x + dir_step_x[effect->direction];
            effect->tile_x = tile_x;
            effect->last_tile_x = tile_x;
            tile_y = owner_sprite->tile_y + dir_step_y[effect->direction];
            effect->tile_y = tile_y;
            effect->last_tile_y = tile_y;
            target_tile = owner->creature.target_tile_x;
            phase_or_tile = owner_sprite->tile_x;
            if (target_tile == phase_or_tile) {
                target_tile = owner->creature.target_tile_y;
                phase_or_tile = owner_sprite->tile_y;
                tile_distance = target_tile - phase_or_tile;
            } else {
                tile_distance = target_tile - phase_or_tile;
            }
            tile_distance = abs(tile_distance);
            effect->tiles_left = tile_distance + 1;
        } else {
            effect->tiles_left = SPELL_ASTRAY_TILE_LIMIT;
            effect->target_x = position->x.w.i;
            effect->target_y = position->y.w.i;
            effect->target_z = owner->creature.ground_height - 80;
        }
        position->velocity_x.w.i = dir_step_x[effect->direction] * 8;
        position->velocity_y.w.i = dir_step_y[effect->direction] * 8;
        effect->spell.phase++;
        break;

    case BLOCKABLE_SPELL_TRAVEL:
        position->x.v += position->velocity_x.v;
        x_velocity = position->velocity_x.v + (position->velocity_x.v >> 4);
        position->velocity_x.v = x_velocity;
        if ((x_velocity < 0 ? -x_velocity : x_velocity) > WORLD_UNITS(32)) {
            x_velocity = x_velocity > 0 ? WORLD_UNITS(32) : -WORLD_UNITS(32);
            position->velocity_x.v = x_velocity;
        }
        position->y.v += position->velocity_y.v;
        y_velocity = position->velocity_y.v + (position->velocity_y.v >> 4);
        position->velocity_y.v = y_velocity;
        if ((y_velocity < 0 ? -y_velocity : y_velocity) > WORLD_UNITS(32)) {
            y_velocity = y_velocity > 0 ? WORLD_UNITS(32) : -WORLD_UNITS(32);
            position->velocity_y.v = y_velocity;
        }
        probe_height = effect->height.v;
        probe_height += ((effect->target_z << 16) - probe_height) >> 4;
        effect->height.v = probe_height;
        sprite_height = position->z.v;
        sprite_height += ((effect->target_z << 16) - sprite_height) >> 4;
        position->z.v = sprite_height;
        bob_offset = rsin(effect->age << 7);
        position->z.v += bob_offset << 6;
        create_mesh_fade_effect(position, sprite);
        effect->tile_x = position->x.w.i / TILE_SIZE;
        effect->tile_y = position->y.w.i / TILE_SIZE;
        if (effect->last_tile_x == effect->tile_x && effect->last_tile_y == effect->tile_y) {
            break;
        }
        if (owner->creature.target != NULL) {
            if (effect->near_cue_played == 0) {
                s32 target_distance = get_byte_coordinate_chebyshev_distance(
                    (u8)effect->tile_x,
                    (u8)effect->tile_y,
                    (u8)owner->creature.target_tile_x,
                    (u8)owner->creature.target_tile_y);
                target_distance = (s16)target_distance;
                if (target_distance < 5) {
                    effect->near_cue_played = 1;
                    play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                }
            }
        }
        if (owner->creature.target != NULL) {
            if (owner->creature.target_tile_x == effect->tile_x && owner->creature.target_tile_y == effect->tile_y) {
                s16 target_height;

                position->x.w.i = tile_center(owner->creature.target_tile_x);
                position->y.w.i = tile_center(owner->creature.target_tile_y);
                position->z.w.i = effect->target_z;
                create_mesh_fade_effect(position, sprite);
                target_actor = owner->creature.target;
                target_height = target_actor->creature.ground_height;
                effect->spell.phase++;
                radial_emitter_target_height = target_height;
                break;
            }
        }

        effect->last_tile_x = effect->tile_x;
        effect->last_tile_y = effect->tile_y;
        tiles_left = --effect->tiles_left;
        if (tiles_left != 0) {
            collision = is_position_blocked_or_without_floor(tile_center(effect->tile_x),
                                                             tile_center(effect->tile_y), effect->height.w.i);
            if (collision == 0) {
                break;
            }
        }
        effect->spell.phase = BLOCKABLE_SPELL_MISS;
        break;

    case BLOCKABLE_SPELL_IMPACT:
        ratan2(position->velocity_x.w.i, position->velocity_y.w.i);
        target_object = owner->creature.target;
        effect->ring = create_object_ring_effect(
            effect, position, target_object->creature.ground_height, target_object);
        if (effect->ring == NULL) {
            break;
        }
        effect->spell.phase++;
    /* fallthrough */
    case BLOCKABLE_SPELL_APPLY:
        sprite->color.c.r -= sprite->color.c.r >> 2;
        sprite->color.c.g -= sprite->color.c.g >> 2;
        sprite->color.c.b -= sprite->color.c.b >> 2;
        if ((effect->ring->flags & NODE_REMOVE) == 0) {
            break;
        }
        if (owner->creature.target != NULL) {
            apply_timed_status_to_target(owner->creature.target,
                                         effect->spell.variant, owner);
        }
        effect->spell.phase = BLOCKABLE_SPELL_END;
        break;

    case BLOCKABLE_SPELL_MISS: {
        s32 target_height;
        s32 height;

        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        target_height = effect->target_z << 16;
        height = position->z.v;
        height += (target_height - height) >> 4;
        position->z.v = height;
        sprite->color.c.r -= sprite->color.c.r >> 1;
        sprite->color.c.g -= sprite->color.c.g >> 1;
        sprite->color.c.b -= sprite->color.c.b >> 1;
        create_mesh_fade_effect(position, sprite);
        if (sprite->color.c.r < 2) {
            effect->spell.phase++;
        }
        break;
    }

    case BLOCKABLE_SPELL_END:
        if (radial_sequence_frame_activity_count != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(effect);
    }
    radial_sequence_frame_activity_count = 0;
    effect->age++;
}

/* RadialColorEffectBody.state controls the ring and the target tint. */
enum RadialColorState {
    RADIAL_COLOR_BEGIN = 0, /* Suppress status tinting on the target and start coloring it */
    RADIAL_COLOR_TINT_TARGET = 1, /* Dim red and green and raise blue while waiting for the ring */
    RADIAL_COLOR_BRIGHTEN = 2, /* Build up both ring colors and emit falling sprites */
    RADIAL_COLOR_FLICKER = 3, /* Vary the secondary color until the ring breaks into fragments */
    /* Fade the ring, return the target to neutral gray and allow status tinting again */
    RADIAL_COLOR_FADE_AND_RESTORE = 4,
};

/* Tints the target blue while the ring's colours build up and flicker, then fades them out and brings the target
 * back to neutral colour. */
void update_radial_color_effect(RadialColorEffectBody *effect, ObjectPosition *pos) {
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    s32 burst_index;
    SpriteColor *primary_rgb_2;
    SpriteColor *secondary_rgb_2;
    s32 neutral_level;
    s32 effect_count;
    u32 target_flags;
    u32 clear_effect_mask;
    ActorRecord *fade_object;

    radial_sequence_frame_activity_count++;
    switch (effect->state) {
    case RADIAL_COLOR_BEGIN:
        target = effect->target;
        target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        effect->state++;

    /* fallthrough */
    case RADIAL_COLOR_TINT_TARGET:
        target_sprite = NODE_HEADER(effect->target)->sprite;
        target_sprite->color.c.r--;
        if (target_sprite->color.c.r < 0x40) {
            target_sprite->color.c.r = 0x40;
        }
        target_sprite->color.c.g--;
        if (target_sprite->color.c.g < 0x40) {
            target_sprite->color.c.g = 0x40;
        }
        target_sprite->color.c.b++;
        if (target_sprite->color.c.b >= 0xC1) {
            target_sprite->color.c.b = 0xC0;
        }
        if (radial_emitter_ring_ready_flag != 0) {
            effect->state++;
        }
        break;

    case RADIAL_COLOR_BRIGHTEN: {
        SpriteColor *primary_rgb;
        SpriteColor *secondary_rgb;

        effect->timer++;
        radial_effect_colors.c.r = effect->timer * 2;
        primary_rgb = &radial_effect_colors;
        primary_rgb->c.g = effect->timer * 4;
        primary_rgb->c.b = effect->timer * 14;
        radial_effect_secondary_color.c.r = effect->timer * 10;
        secondary_rgb = &radial_effect_secondary_color;
        secondary_rgb->c.g = effect->timer * 11;
        secondary_rgb->c.b = effect->timer * 14;

        for (burst_index = 0; burst_index < 4; burst_index++) {
            create_falling_fading_sprite(pos->x.w.i, pos->y.w.i, pos->z.w.i);
        }
        if (effect->timer >= 16) {
            effect->timer = 160;
            effect->state++;
        }
        break;
    }

    case RADIAL_COLOR_FLICKER: {
        SpriteColor *random_rgb;

        radial_effect_secondary_color.c.r = (rand() % 0x3F) - 0x80;
        random_rgb = &radial_effect_secondary_color;
        random_rgb->c.g = (rand() % 0x3F) - 0x80;
        effect->timer -= last_frame_ticks;
        if (effect->timer <= 0) {
            create_quad_fragment_effects();
            effect->timer = 16;
            effect->state++;
        }
        break;
    }

    case RADIAL_COLOR_FADE_AND_RESTORE:
        radial_effect_colors.c.r += -radial_effect_colors.c.r / effect->timer;
        primary_rgb_2 = &radial_effect_colors;
        primary_rgb_2->c.g += -primary_rgb_2->c.g / effect->timer;
        primary_rgb_2->c.b += -primary_rgb_2->c.b / effect->timer;
        radial_effect_secondary_color.c.r += -radial_effect_secondary_color.c.r / effect->timer;
        secondary_rgb_2 = &radial_effect_secondary_color;
        secondary_rgb_2->c.g += -secondary_rgb_2->c.g / effect->timer;
        secondary_rgb_2->c.b += -secondary_rgb_2->c.b / effect->timer;

        target_sprite = NODE_HEADER(effect->target)->sprite;
        neutral_level = COLOR_NEUTRAL_LEVEL;
        target_sprite->color.c.r += (neutral_level - target_sprite->color.c.r) / effect->timer;
        target_sprite->color.c.g += (neutral_level - target_sprite->color.c.g) / effect->timer;
        target_sprite->color.c.b += (neutral_level - target_sprite->color.c.b) / effect->timer;
        effect->timer--;
        if (effect->timer <= 0) {
            clear_effect_mask = ~ACTOR_NO_STATUS_TINT;
            target_sprite->color.c.r = neutral_level;
            target_sprite->color.c.g = neutral_level;
            target_sprite->color.c.b = neutral_level;
            fade_object = effect->target;
            effect_count = radial_ring_active_effect_count[0];
            target_flags = fade_object->creature.state_flags;
            effect_count--;
            radial_ring_active_effect_count[0] = effect_count;
            target_flags &= clear_effect_mask;
            fade_object->creature.state_flags = target_flags;
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    effect->ticks++;
}

/* Creates the ring at the origin for the target, with 16 particle emitters around it, and returns it. */
void *create_object_ring_effect(RadialSequenceBody *controller, ObjectPosition *origin, s32 unused,
                                ActorRecord *target) {
    RadialColorEffectBody *body;
    ObjectNodeHeader *parent;
    s32 step;
    ObjectPosition *child;
    ObjectNodeHeader *object;
    u16 counter;

    object = alloc_list_node(NODE_SPRITE, &NODE_HEADER(controller)->next);
    if (object != NULL) {
        counter = radial_ring_active_effect_count[0];
        object->update_callback = update_radial_color_effect;
        radial_ring_active_effect_count[0] = counter + 1;
        register_node(object, queue_glow_grid_quads);

        child = object->position;
        child->x.w.i = origin->x.w.i;
        step = 0;
        child->y.w.i = origin->y.w.i;
        child->z.w.i = origin->z.w.i;

        parent = NODE_HEADER(controller);
        body = NODE_BODY(object);
        body->target = target;

        do {
            create_offset_particle_emitter(child, step << 8, 64, -256, parent);
            step += 1;
        } while (step < GLOW_COLUMN_COUNT);
    }
    return object;
}

/* Fade the colour by 1/8 per call and mark the effect (header and global
 * flags) finished once red falls below eight.  effect is the effect's record; its header precedes it. */
void update_mesh_fade_color(void *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 red;
    u8 green;
    u8 blue;

    radial_sequence_frame_activity_count++;

    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 3);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 3);
    sprite->color.c.b = blue - (blue >> 3);

    if (sprite->color.c.r < 8) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a fade object (updated each frame by update_mesh_fade_color) whose start point is the position
 * and whose end point is the position minus its velocity. Store the end point in the
 * new position's velocity fields and copy the sprite settings. */
ObjectNodeHeader *create_mesh_fade_effect(ObjectPosition *position, SpriteFrameState *source_sprite) {
    ObjectPosition *trail_position;
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;

    object = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = update_mesh_fade_color;
        register_node(object, draw_linked_segment_aligned_quads);
        trail_position = object->position;
        trail_position->x.w.i = position->x.w.i;
        trail_position->y.w.i = position->y.w.i;
        trail_position->z.w.i = position->z.w.i;
        RADIAL_LINE_END_X(trail_position) = ((u32)position->x.v >> 16) - ((u32)position->velocity_x.v >> 16);
        RADIAL_LINE_END_Y(trail_position) = ((u32)position->y.v >> 16) - ((u32)position->velocity_y.v >> 16);
        RADIAL_LINE_END_Z(trail_position) = ((u32)position->z.v >> 16) - ((u32)position->velocity_z.v >> 16);
        sprite = object->sprite;
        sprite->scale_x = source_sprite->scale_x;
        sprite->scale_y = source_sprite->scale_y;
        sprite->color.word = source_sprite->color.word;
        sprite->source = source_sprite->source;
        sprite->flags = source_sprite->flags;
    }
    return object;
}

typedef struct EmptyCallArg {
} EmptyCallArg;

extern u32 RotTransPers4(
    void *, void *, void *, void *, void *, void *, void *, void *, void *, void *, ...);

/*
 * Joins adjacent 16-vertex rows of radial_glow_vertices with translucent shaded quads, alternating the
 * two edge colors by row. Projects each quad and queues it with its draw mode when its biased
 * depth is below 0x1E0, then saves the primitive cursor.
 */
s32 queue_glow_grid_quads(RadialColorEffectBody *unused_effect, ObjectPosition *unused_position,
                          SpriteFrameState *unused_sprite) {
    s32 quad_index = 0;
    PackedShadedQuadScratch *scratch = PACKED_SHADED_QUAD_SCRATCH;
    GpuContext *draw_buffer = g_game_work.draw_buffer;
    void *primitive_start = draw_buffer->packetCursor;
    GpuContext **state_slot;

    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = primitive_start;

    /* BYTES: The loop ends with a store through this address. Stored straight to the work area, the code differs. */
    state_slot = &g_game_work.draw_buffer;
    if (radial_glow_quad_count > 0) {
        do {
            POLY_G4 *quad;
            RotatingQuadVertex *next_row;
            u32 far_next_xy;
            s32 row_start;
            s32 far_index;
            u16 near_z;
            u16 far_z;
            u32 *last_corner;
            EmptyCallArg late_stores;

            row_start = quad_index & ~GLOW_COLUMN_MASK;
            quad = scratch->packet_cursor;
            scratch->packet_cursor = quad + 1;
            scratch->vertices[0].packed.xy = radial_glow_vertices[quad_index].xy.word;
            scratch->vertices[1].packed.xy =
                radial_glow_vertices[row_start + ((quad_index + 1) & GLOW_COLUMN_MASK)].xy.word;
            next_row = &radial_glow_vertices[GLOW_COLUMN_COUNT];
            scratch->vertices[2].packed.xy = next_row[quad_index].xy.word;
            far_next_xy = next_row[row_start + ((quad_index + 1) & GLOW_COLUMN_MASK)].xy.word;
            near_z = radial_glow_vertices[quad_index].z;
            scratch->vertices[0].packed.z = near_z;
            scratch->vertices[1].packed.z = near_z;
            far_index = quad_index + GLOW_COLUMN_COUNT;
            far_z = radial_glow_vertices[far_index].z;

            last_corner = &scratch->vertices[3].packed.xy;
            /* BYTES: The trailing argument keeps the final corner stores after the output addresses. */
            scratch->ot_index = RotTransPers4(
                &scratch->vertices[0].packed.xy, &scratch->vertices[1].packed.xy,
                &scratch->vertices[2].packed.xy, last_corner,
                &quad->x0, &quad->x1,
                &quad->x2, &quad->x3,
                &scratch->depth_cue, &scratch->gte_flag,
                (scratch->vertices[3].packed.xy = far_next_xy,
                 scratch->vertices[2].packed.z = far_z,
                 scratch->vertices[3].packed.z = far_z,
                 late_stores));
            scratch->ot_index -= 8;

            if (scratch->ot_index < GPU_ORDER_DEPTH_LIMIT) {
                DR_MODE *draw_mode;

                if ((quad_index % GLOW_ROW_PAIR_SIZE) < GLOW_COLUMN_COUNT) {
                    /* BYTES: colour and command byte are stored as one word; separate members are stored byte by byte. */
                    *(u32 *)&quad->red0 = *(u32 *)&quad->red1 = radial_effect_colors.word;
                    /* BYTES: colour and command byte are stored as one word; separate members are stored byte by byte. */
                    *(u32 *)&quad->red2 = *(u32 *)&quad->red3 = radial_effect_secondary_color.word;
                } else {
                    /* BYTES: colour and command byte are stored as one word; separate members are stored byte by byte. */
                    *(u32 *)&quad->red2 = *(u32 *)&quad->red3 = radial_effect_colors.word;
                    /* BYTES: colour and command byte are stored as one word; separate members are stored byte by byte. */
                    *(u32 *)&quad->red0 = *(u32 *)&quad->red1 = radial_effect_secondary_color.word;
                }

                SetPolyG4(quad);
                quad->code |= GPU_CODE_SEMI_TRANS;
                AddPrim(scratch->ordering_table + scratch->ot_index, quad);

                draw_mode = scratch->packet_cursor;
                scratch->packet_cursor = draw_mode + 1;
                SetDrawMode(draw_mode, 0, GPU_DITHER_OFF,
                            GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);
                AddPrim(scratch->ordering_table + scratch->ot_index,
                        draw_mode);
            }

            quad_index++;
        } while (quad_index < radial_glow_quad_count);
    }
    (*state_slot)->packetCursor = scratch->packet_cursor;
    return 0;
}

#define COUNTER radial_sequence_frame_activity_count

/* Steps one blue line: growth, a wait for radial_emitter_ring_ready_flag, 16 ticks, then it shrinks away and is
 * removed. Growing, it may add a smaller child; slot 0x6F sets the flag.
 */
void update_offset_particle_emitter(GradientLineParticleBody *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    u16 height_offset;
    s16 radius;
    s32 particle_angle;
    s32 shifted_offset;
    ObjectNodeHeader *owner;

    COUNTER++;

    switch (effect->phase) {
    case GRADIENT_LINE_EXTEND:
        sprite->depth_bias += 128;
        if (sprite->depth_bias > GRADIENT_LINE_FULL_BLEND) {
            sprite->depth_bias = GRADIENT_LINE_FULL_BLEND;
            if (effect->slot < GLOW_PARENT_SLOT_LIMIT) {
                radius = effect->radius;
                height_offset = effect->height_offset;
                particle_angle = effect->angle;
                radius -= radius >> 3;
                effect->radius = radius;
                height_offset += 128;
                owner = NODE_HEADER(effect);
                effect->height_offset = height_offset;
                shifted_offset = height_offset << 16;
                create_offset_particle_emitter(position, particle_angle, effect->radius,
                                               shifted_offset >> 16, owner);
            }
            effect->phase++;
            if (effect->slot == GLOW_RING_READY_SLOT) {
                radial_emitter_ring_ready_flag = 1;
            }
        }
        break;
    case GRADIENT_LINE_WAIT_RELEASE:
        if (radial_emitter_ring_ready_flag != 0) {
            sprite->depth_bias = -GRADIENT_LINE_FULL_BLEND;
            effect->delay = 16;
            effect->phase++;
        }
        break;
    case GRADIENT_LINE_HOLD:
        effect->delay--;
        if (effect->delay > 0) {
            break;
        }
        effect->phase++;
                        /* fall through */
    case GRADIENT_LINE_RETRACT:
        sprite->depth_bias += 128;
        if (sprite->depth_bias >= 0) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    default:
        break;
    }
    sprite->color.c.r = 0x20;
    sprite->color.c.g = 0x40;
    sprite->color.c.b = 0xE0;
}
extern s32 RotTransPers(void *, void *, void *, void *);

/* Draws each linked line from full to half colour, with an end moved by the sprite's depth bias. With a bias of 0 or
 * more it may save that end in radial_glow_vertices.
 */
s32 queue_shaded_line_chain(GradientLineParticleBody *first_line, ObjectPosition *position, SpriteFrameState *sprite) {
    GpuContext *render_data = g_game_work.draw_buffer;
    GradientLineParticleBody *current_line = first_line;
    /* Both line creators store the second endpoint in the three velocity words. */
    ObjectPosition *points = position;
    SpriteFrameState *line = sprite;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GradientLinePacket *line_packet;
    GradientLinePacket *packet;
    u16 red_blue;
    u8 green;
    ObjectNodeHeader *next_node;
    s32 avg_depth;
    s16 blend;
    struct DR_MODE *draw_mode;
    s32 point_index;
    s32 color_word;
    GpuContext **draw_buffer_slot = &g_game_work.draw_buffer;
    scratch->packet_cursor = render_data->packetCursor;
    scratch->ordering_table = &render_data->orderTag[GPU_ORDER_DEPTH_BASE];
    for (;;) {
        line_packet = scratch->packet_cursor;
        scratch->packet_cursor = line_packet + 1;
        blend = line->depth_bias;
        if (blend >= 0) {
            scratch->position.vx = RADIAL_LINE_END_X(points);
            scratch->position.vy = RADIAL_LINE_END_Y(points);
            scratch->position.vz = RADIAL_LINE_END_Z(points);
            scratch->sort_depth =
                RotTransPers(&scratch->position, &line_packet->xy0, &scratch->depth_cue, &scratch->gte_flag);
            scratch->position.vx =
                RADIAL_LINE_END_X(points) +
                (((points->x.w.i - RADIAL_LINE_END_X(points)) * line->depth_bias) >> 8);
            scratch->position.vy =
                RADIAL_LINE_END_Y(points) +
                (((points->y.w.i - RADIAL_LINE_END_Y(points)) * line->depth_bias) >> 8);
            scratch->position.vz =
                RADIAL_LINE_END_Z(points) +
                (((points->z.w.i - RADIAL_LINE_END_Z(points)) * line->depth_bias) >> 8);
            point_index = current_line->slot + GLOW_COLUMN_COUNT;
            if (radial_glow_quad_count < point_index) {
                RotatingQuadVertex *point_table = radial_glow_vertices;
                s32 table_index;
                u16 coord;
                point_table[point_index].xy.parts.x = scratch->position.vx;
                table_index = current_line->slot;
                coord = scratch->position.vy;
                table_index += GLOW_COLUMN_COUNT;
                point_table[table_index].xy.parts.y = coord;
                table_index = current_line->slot;
                coord = scratch->position.vz;
                table_index += GLOW_COLUMN_COUNT;
                point_table[table_index].z = coord;
            }
        } else {
            scratch->position.vx = points->x.w.i -
                                   (((RADIAL_LINE_END_X(points) - points->x.w.i) * blend) >> 8);
            scratch->position.vy =
                points->y.w.i -
                (((RADIAL_LINE_END_Y(points) - points->y.w.i) * line->depth_bias) >> 8);
            scratch->position.vz =
                points->z.w.i -
                (((RADIAL_LINE_END_Z(points) - points->z.w.i) * line->depth_bias) >> 8);
            scratch->sort_depth =
                RotTransPers(&scratch->position, &line_packet->xy0, &scratch->depth_cue, &scratch->gte_flag);
            scratch->position.vx = points->x.w.i;
            scratch->position.vy = points->y.w.i;
            scratch->position.vz = points->z.w.i;
        }
        avg_depth = scratch->sort_depth + RotTransPers(&scratch->position, &line_packet->xy1, &scratch->depth_cue,
                                                       &scratch->gte_flag);
        avg_depth >>= 1;
        scratch->sort_depth = avg_depth;
        if ((u32)avg_depth < GPU_ORDER_DEPTH_LIMIT) {
            packet = line_packet;
            packet->tag.len = (color_word = line->color.word, GPU_LINE_G2_LENGTH);
            packet->color0.word = color_word;
            red_blue = packet->color0.c.r;
            packet->color0.c.cd = GPU_LINE_G2 | GPU_CODE_SEMI_TRANS;
            green = packet->color0.c.g;
            red_blue >>= 1;
            packet->color1.c.r = red_blue;
            red_blue = packet->color0.c.b;
            green >>= 1;
            packet->color1.c.g = green;
            red_blue >>= 1;
            packet->color1.c.b = red_blue;
            AddPrim(scratch->ordering_table + scratch->sort_depth, packet);
            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, NULL);
            AddPrim(scratch->ordering_table + scratch->sort_depth, draw_mode);
        }
        next_node = NODE_HEADER(current_line)->chain_next;
        if (next_node != NULL) {
            current_line = NODE_BODY(next_node);
            points = next_node->position;
            line = next_node->sprite;
            continue;
        }
        break;
    }
    (*draw_buffer_slot)->packetCursor = scratch->packet_cursor;
    return 0;
}

s32 rcos(s32);

/* The three velocity fields store the line endpoint at the origin.
 * Copy it into the current and following rows of the glow grid. */
void *create_offset_particle_emitter(ObjectPosition *origin, s16 angle, s16 radius, s16 height_offset,
                                     ObjectNodeHeader *parent) {
    s16 height;
    s16 slot;
    ObjectPosition *line;
    ObjectNodeHeader *object;
    GradientLineParticleBody *color_or_body;
    u32 *color;

    object = alloc_list_node(NODE_SPRITE | NODE_EVICTABLE, &parent->next);
    if (object != NULL) {
        object->update_callback = update_offset_particle_emitter;
        register_node(object, queue_shaded_line_chain);
        line = object->position;
        line->x.w.i = origin->x.w.i + ((rcos(angle) * radius) >> 15);
        line->y.w.i = origin->y.w.i + ((rsin(angle) * radius) >> 15);
        height = origin->z.w.i + (height_offset >> 3);
        line->z.w.i = height;
        if (radial_emitter_target_height < height) {
            line->z.w.i = radial_emitter_target_height;
        }
        RADIAL_LINE_END_X(line) = origin->x.w.i;
        RADIAL_LINE_END_Y(line) = origin->y.w.i;
        RADIAL_LINE_END_Z(line) = origin->z.w.i;
        color = &object->sprite->color.word;
        /* BYTES: the packed color and the body share one local; separate locals change the registers. */
        color_or_body = (void *)0xE04020;
        *color = (u32)color_or_body;
        slot = radial_glow_quad_count;
        color_or_body = NODE_BODY(object);
        color_or_body->angle = angle;
        color_or_body->height_offset = height_offset;
        color_or_body->radius = radius;
        color_or_body->slot = slot;
        if (slot < GLOW_QUAD_LIMIT) {
            radial_glow_vertices[slot + GLOW_COLUMN_COUNT].xy.parts.x = radial_glow_vertices[slot].xy.parts.x =
                RADIAL_LINE_END_X(line);
            radial_glow_vertices[slot + GLOW_COLUMN_COUNT].xy.parts.y = radial_glow_vertices[slot].xy.parts.y =
                RADIAL_LINE_END_Y(line);
            radial_glow_vertices[slot + GLOW_COLUMN_COUNT].z = radial_glow_vertices[slot].z = RADIAL_LINE_END_Z(line);
            radial_glow_quad_count = slot + 1;
        }
    }
    return object;
}

/*
 * Integrates velocity with X/Y damping and Z acceleration 0x4000, fades each color channel by one
 * quarter, and advances animation. Flags removal when the signed 16-bit lifetime expires.
 */
void update_falling_fading_sprite(FallingFadingSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 *counter = &radial_sequence_frame_activity_count;
    u8 red;
    u8 green;
    u8 blue;

    counter[0]++;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_x.v -= position->velocity_x.v >> 3;
    position->velocity_y.v -= position->velocity_y.v >> 3;
    position->velocity_z.v += WORLD_UNITS(1) / 4;

    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 2);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 2);
    sprite->color.c.b = blue - (blue >> 2);

    advance_sprite_animation_and_textures(sprite);

    body->ticks_left--;
    if (body->ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Create a falling, fading sprite effect at the given position with a small random initial vertical speed. */
void create_falling_fading_sprite(s16 x, s16 y, s16 z) {
    ObjectPosition *transform;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    FallingFadingSpriteBody *body;

    effect = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = update_falling_fading_sprite;
        register_node(effect, project_sprite_chain);
        transform = effect->position;
        transform->x.w.i = x;
        transform->y.w.i = y;
        transform->z.w.i = z;
        transform->velocity_x.w.i = 0;
        transform->velocity_y.w.i = 0;
        transform->velocity_z.w.i = rand() & 7;
        sprite = effect->sprite;
        sprite->color.word = COLOR_NEUTRAL;
        select_record_entry_and_value(sprite, &falling_fading_sprite_entries, 0);
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        body = NODE_BODY(effect);
        body->ticks_left = 16;
    }
}

extern void PushMatrix(void);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern void RotMatrix(void *, void *);

/* Rotate and move an effect quad, fade its colors, and flag it when its lifetime ends. */
void update_rotating_quad_effect(RadialQuadBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 angles[3];
    s32 matrix[GTE_MATRIX_WORDS];
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    s32 origin_z;
    u16 vertex_z;
    u16 update_count;
    u16 relative_z;
    s16 ticks_left;
    s32 ticks_test;

    scratch->vertices[0].vx = effect->vertices[0].xy.parts.x - position->x.w.i;
    scratch->vertices[1].vx = effect->vertices[1].xy.parts.x - position->x.w.i;
    scratch->vertices[2].vx = effect->vertices[2].xy.parts.x - position->x.w.i;
    scratch->vertices[3].vx = effect->vertices[3].xy.parts.x - position->x.w.i;
    scratch->vertices[0].vy = effect->vertices[0].xy.parts.y - position->y.w.i;
    scratch->vertices[1].vy = effect->vertices[1].xy.parts.y - position->y.w.i;
    scratch->vertices[2].vy = effect->vertices[2].xy.parts.y - position->y.w.i;
    scratch->vertices[3].vy = effect->vertices[3].xy.parts.y - position->y.w.i;
    scratch->vertices[0].vz = effect->vertices[0].z - position->z.w.i;
    scratch->vertices[1].vz = effect->vertices[1].z - position->z.w.i;

    update_count = radial_sequence_frame_activity_count;
    vertex_z = effect->vertices[2].z;
    origin_z = (u16)position->z.w.i;
    update_count++;
    relative_z = vertex_z - origin_z;
    radial_sequence_frame_activity_count = update_count;
    scratch->vertices[2].vz = relative_z;
    scratch->vertices[3].vz = effect->vertices[3].z - position->z.w.i;
    PushMatrix();

    angles[0] = sprite->angle_x;
    angles[1] = sprite->angle_y;
    angles[2] = 0;
    matrix[GTE_MATRIX_TZ_WORD] = 0;
    matrix[GTE_MATRIX_TY_WORD] = 0;
    matrix[GTE_MATRIX_TX_WORD] = 0;
    RotMatrix(angles, matrix);
    SetTransMatrix(matrix);
    SetRotMatrix(matrix);

    RotTransSV(&scratch->vertices[0], &scratch->rotated[0].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[1], &scratch->rotated[1].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[2], &scratch->rotated[2].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[3], &scratch->rotated[3].vector, &scratch->gte_flag);
    PopMatrix();

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;

    effect->vertices[0].xy.parts.x = scratch->rotated[0].vector.vx + position->x.w.i;
    effect->vertices[1].xy.parts.x = scratch->rotated[1].vector.vx + position->x.w.i;
    effect->vertices[2].xy.parts.x = scratch->rotated[2].vector.vx + position->x.w.i;
    effect->vertices[3].xy.parts.x = scratch->rotated[3].vector.vx + position->x.w.i;
    effect->vertices[0].xy.parts.y = scratch->rotated[0].vector.vy + position->y.w.i;
    effect->vertices[1].xy.parts.y = scratch->rotated[1].vector.vy + position->y.w.i;
    effect->vertices[2].xy.parts.y = scratch->rotated[2].vector.vy + position->y.w.i;
    effect->vertices[3].xy.parts.y = scratch->rotated[3].vector.vy + position->y.w.i;
    effect->vertices[0].z = scratch->rotated[0].vector.vz + position->z.w.i;

    effect->vertices[1].z = scratch->rotated[1].vector.vz + position->z.w.i;
    effect->vertices[2].z = scratch->rotated[2].vector.vz + position->z.w.i;
    effect->vertices[3].z = scratch->rotated[3].vector.vz + position->z.w.i;
    effect->colors[0].c.r -= effect->colors[0].c.r / effect->frames_left;
    effect->colors[0].c.g -= effect->colors[0].c.g / effect->frames_left;
    effect->colors[0].c.b -= effect->colors[0].c.b / effect->frames_left;
    effect->colors[1].c.r -= effect->colors[1].c.r / effect->frames_left;
    effect->colors[1].c.g -= effect->colors[1].c.g / effect->frames_left;
    effect->colors[1].c.b -= effect->colors[1].c.b / effect->frames_left;
    ticks_left = --effect->frames_left;
    ticks_test = ticks_left << 16;

    if (ticks_test <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/*
 * Projects each linked quad with a depth bias of -8 and queues its translucent shaded packet and
 * draw-mode packet for depths below 0x1E0, then saves the packet cursor.
 */
s32 queue_linked_shaded_quads(RadialQuadBody *quad, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    GpuContext **draw_buffer_slot = &g_game_work.draw_buffer;
    PackedShadedQuadScratch *scratch = PACKED_SHADED_QUAD_SCRATCH;
    POLY_G4 *packet;
    DR_MODE *mode_packet;
    u32 depth_bucket;
    s32 first_color;
    s32 second_color;
    ObjectNodeHeader *next_node;
    s32 vertex3_xy;
    GpuContext *render_state;
    void *packet_start;

    render_state = draw_buffer_slot[0];
    packet_start = render_state->packetCursor;
    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;
    do {
        packet = scratch->packet_cursor;
        scratch->packet_cursor = packet + 1;
        /* Copy each XY pair as a word and Z as a halfword. */
        scratch->vertices[0].packed.xy = quad->vertices[0].xy.word;
        scratch->vertices[1].packed.xy = quad->vertices[1].xy.word;
        scratch->vertices[2].packed.xy = quad->vertices[2].xy.word;
        vertex3_xy = quad->vertices[3].xy.word;
        scratch->vertices[0].packed.z = quad->vertices[0].z;
        scratch->vertices[1].packed.z = quad->vertices[1].z;
        scratch->vertices[2].packed.z = quad->vertices[2].z;
        scratch->vertices[3].packed.xy = vertex3_xy;
        scratch->vertices[3].packed.z = quad->vertices[3].z;
        depth_bucket = RotTransPers4(&scratch->vertices[0].vector, &scratch->vertices[1].vector,
                                     &scratch->vertices[2].vector, &scratch->vertices[3].vector, &packet->x0,
                                     &packet->x1, &packet->x2, &packet->x3, &scratch->depth_cue, &scratch->gte_flag) -
                       8;
        scratch->ot_index = depth_bucket;
        if (depth_bucket < GPU_ORDER_DEPTH_LIMIT) {
            first_color = quad->colors[0].word;
            /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
            *(s32 *)&packet->red1 = first_color;
            /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
            *(s32 *)&packet->red0 = first_color;
            second_color = quad->colors[1].word;
            /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
            *(s32 *)&packet->red3 = second_color;
            /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
            *(s32 *)&packet->red2 = second_color;
            SetPolyG4(packet);
            packet->code |= GPU_CODE_SEMI_TRANS;
            AddPrim(scratch->ordering_table +
                        scratch->ot_index,
                    packet);
            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF,
                        GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);
            AddPrim(scratch->ordering_table +
                        scratch->ot_index,
                    mode_packet);
        }
        next_node = NODE_HEADER(quad)->chain_next;
        if (next_node == NULL) {
            break;
        }
        quad = NODE_BODY(next_node);
    } while (1);
    draw_buffer_slot[0]->packetCursor =
        scratch->packet_cursor;
    return 0;
}

/* Create quad fragments from the vertex grid with randomized motion and rotation. */
void create_quad_fragment_effects(void) {
    RotatingQuadVertex *vertices;
    RotatingQuadVertex *lower_right;
    RotatingQuadVertex *lower_left;
    RotatingQuadVertex *upper_right;
    ObjectNodeHeader *fragment;
    ObjectPosition *motion;
    SpriteFrameState *angles;
    RadialQuadBody *quad;
    s32 quad_index;
    s32 row_start;
    s32 next_column;
    s32 center_x;
    s32 center_y;
    s32 center_z;

    for (quad_index = 0; quad_index < radial_glow_quad_count; quad_index++) {
        vertices = radial_glow_vertices;
        fragment = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
        if (fragment != NULL) {
            fragment->update_callback = update_rotating_quad_effect;
            register_node(fragment, queue_linked_shaded_quads);

            row_start = quad_index & ~GLOW_COLUMN_MASK;
            next_column = (quad_index + 1) & GLOW_COLUMN_MASK;
            upper_right = &vertices[row_start + next_column];
            lower_left = vertices + (u32)(quad_index + GLOW_COLUMN_COUNT);

            motion = fragment->position;
            center_x =
                ((s16)vertices[quad_index].xy.parts.x + (s16)upper_right->xy.parts.x + (s16)lower_left->xy.parts.x +
                 (s16)(lower_right = &vertices[row_start + GLOW_COLUMN_COUNT + next_column])->xy.parts.x) >>
                2;
            center_y = ((s16)vertices[quad_index].xy.parts.y + (s16)upper_right->xy.parts.y +
                        (s16)lower_left->xy.parts.y + (s16)lower_right->xy.parts.y) >>
                       2;
            center_z = (vertices[quad_index].z + upper_right->z + lower_left->z + lower_right->z) >> 2;
            motion->x.w.i = center_x;
            motion->y.w.i = center_y;
            motion->z.w.i = center_z;

            motion->velocity_x.v = ((rand() & 0xF) - 8) << 16;
            motion->velocity_y.v = ((rand() & 0xF) - 8) << 16;
            motion->velocity_z.v = ((rand() & 0xF) - 8) << 16;

            angles = fragment->sprite;
            angles->angle_x = (rand() & 0x1FF) - 0x100;
            angles->angle_y = (rand() & 0x1FF) - 0x100;

            quad = NODE_BODY(fragment);
            quad->frames_left = 32;
            quad->vertices[0].xy.word = vertices[quad_index].xy.word;
            quad->vertices[0].z = vertices[quad_index].z;
            quad->vertices[1].xy.word = upper_right->xy.word;
            quad->vertices[1].z = upper_right->z;
            quad->vertices[2].xy.word = (radial_glow_vertices + GLOW_COLUMN_COUNT)[quad_index].xy.word;
            quad->vertices[2].z = lower_left->z;
            quad->vertices[3].xy.word = (radial_glow_vertices + GLOW_COLUMN_COUNT)[row_start + next_column].xy.word;
            quad->vertices[3].z = lower_right->z;

            if ((quad_index % GLOW_ROW_PAIR_SIZE) < GLOW_COLUMN_COUNT) {
                quad->colors[0].word = radial_effect_colors.word;
                quad->colors[1].word = radial_effect_secondary_color.word;
            } else {
                quad->colors[1].word = radial_effect_colors.word;
                quad->colors[0].word = radial_effect_secondary_color.word;
            }
        }
    }
    radial_glow_quad_count = 0;
}

/* Unless a mirror or shield of the target catches the spell, tries to give the target a Water Mirror for 4 plus a
 * quarter of the low byte of the value. */
void apply_timed_status_to_target(ActorRecord *target, s32 variant, ActorRecord *source) {
    u8 variant_byte = variant;
    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WATER, source) == 0) {
        u32 scaledLowByte = variant_byte;
        scaledLowByte >>= 2;
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero misreports slot 0 as failure and -1 as success.
         * Slot-0 success loses its message; rejected insertion prints success.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if ((set_or_clear_actor_status_slot(target, STATUS_WATER_MIRROR, scaledLowByte + 4) << 16) != 0) {
            display_message_after_actor_name(target, dungeon_magic_reflect_gained_tail_message);
        }
    }
}
