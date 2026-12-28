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
#include "dungeon/effect/sprite/create_radial_effect_from_source.h"
#include "shared/entity.h"
#include "modules/dungeon_native_abi.h"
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
void (*const dungeon_18a6800_entry)(RadialSequenceBody *, ObjectPosition *, SpriteFrameState *) = update_demirror_spell;

/* Initialize and update a moving effect through targeting, collision, and fading states. */
void update_demirror_spell(RadialSequenceBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *owner;
    ObjectNodeHeader *owner_base;
    ObjectPosition *owner_motion;
    ActorRecord *target_object;
    ActorRecord *target_actor;
    s32 state;
    u16 owner_flags;
    SVECTOR surface_pos;
    GpuRectBuffer texture_rect;
    s16 y_direction;
    s16 direction_2;
    s32 x_velocity;
    s32 y_velocity;
    s32 height_2;
    s32 bob_offset;
    s32 tile_coord_2;
    u8 x_2;
    u8 y_2;
    s16 timer;
    s32 collision;

    owner = effect->spell.caster;
    state = effect->spell.phase;
    owner_base = NODE_HEADER(owner);
    owner_motion = owner_base->position;
    switch (state) {
    case BLOCKABLE_SPELL_BEGIN:
        texture_rect.words[0] = RECT_WORD(0x340, 0x100);
        texture_rect.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(radial_sequence_ellipse_parameters, &texture_rect, 1, 0);

        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = 0x555;
        sprite->source = radial_sequence_sprite_commands;
        radial_ring_active_effect_count[0] = 0;
        radial_emitter_ring_ready_flag = 0;
        radial_glow_quad_count = 0;
        radial_effect_colors.word = 0;
        owner_flags = owner->creature.facing;
        radial_effect_secondary_color.word = 0;
        effect->direction = FACING_DIRECTION(owner_flags);
        effect->spell.phase++;

    /* fallthrough */
    case BLOCKABLE_SPELL_AIM:
        if (get_sprite_attachment_vector(
                owner_base->sprite->source,
                owner_base->sprite, &surface_pos, 0) == 0) {
            if ((owner_base->sprite->flags & SPRITE_OFFSCREEN) == 0) {
                break;
            }
        }

        motion->x.w.i = owner_motion->x.w.i;
        motion->y.w.i = owner_motion->y.w.i;
        if (owner_base->sprite->flags & SPRITE_OFFSCREEN) {
            motion->z.w.i = owner_motion->z.w.i - 64;
            effect->height.w.i = motion->z.w.i;
        } else {
            motion->z.w.i = owner_motion->z.w.i + surface_pos.vz;
            effect->height.w.i = motion->z.w.i;
        }

        if ((*effect->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }
        if ((effect->draw_flags & 4) == 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->draw_flags |= 4;
        }

        if (owner->creature.target != 0) {
            u8 target_kind;
            u8 *height_offsets;
            s16 x_step_direction;
            u8 tile_x;
            s16 direction_3;
            u8 tile_y;
            s32 owner_tile;
            s32 tile_distance;
            ObjectPosition *target_position;
            SpriteFrameState *owner_sprite;

            target_position = NODE_HEADER(owner->creature.target)->position;
            effect->target_x = target_position->x.w.i;
            effect->target_y = target_position->y.w.i;

            height_offsets = entity_height_offsets;
            target_actor = owner->creature.target;
            target_kind = target_actor->creature.species;
            effect->target_z =
                target_position->z.w.i - height_offsets[target_kind];
            x_step_direction = effect->direction;
            owner_sprite = NODE_HEADER(owner)->sprite;
            tile_x = owner_sprite->tile_x +
                    dir_step_x[x_step_direction];
            effect->tile_x = tile_x;
            effect->last_tile_x = tile_x;
            direction_3 = effect->direction;
            tile_y = owner_sprite->tile_y +
                    dir_step_y[direction_3];
            effect->tile_y = tile_y;
            effect->last_tile_y = tile_y;
            owner_tile = owner->creature.target_tile_x;
            state = owner_sprite->tile_x;
            if (owner_tile == state) {
                owner_tile = owner->creature.target_tile_y;
                state = owner_sprite->tile_y;
                tile_distance = owner_tile - state;
            } else {
                tile_distance = owner_tile - state;
            }
            tile_distance = abs(tile_distance);
            effect->tiles_left = tile_distance + 1;
        } else {
            effect->tiles_left = 8;
            effect->target_x = motion->x.w.i;
            effect->target_y = motion->y.w.i;
            effect->target_z = owner->creature.ground_height - 80;
        }
        direction_2 = effect->direction;
        motion->velocity_x.w.i =
            dir_step_x[direction_2] * 8;
        y_direction = effect->direction;
        motion->velocity_y.w.i =
            dir_step_y[y_direction] * 8;
        effect->spell.phase++;
        break;

    case BLOCKABLE_SPELL_TRAVEL:
        motion->x.v += motion->velocity_x.v;
        x_velocity = motion->velocity_x.v + (motion->velocity_x.v >> 4);
        motion->velocity_x.v = x_velocity;
        if ((x_velocity < 0 ? -x_velocity : x_velocity) > 0x200000) {
            x_velocity = x_velocity > 0 ? 0x200000 : -0x200000;
            motion->velocity_x.v = x_velocity;
        }
        motion->y.v += motion->velocity_y.v;
        y_velocity = motion->velocity_y.v + (motion->velocity_y.v >> 4);
        motion->velocity_y.v = y_velocity;
        if ((y_velocity < 0 ? -y_velocity : y_velocity) > 0x200000) {
            y_velocity = y_velocity > 0 ? 0x200000 : -0x200000;
            motion->velocity_y.v = y_velocity;
        }
        height_2 = effect->height.v;
        height_2 += ((effect->target_z << 16) - height_2) >> 4;
        effect->height.v = height_2;
        height_2 = motion->z.v;
        height_2 += ((effect->target_z << 16) - height_2) >> 4;
        motion->z.v = height_2;
        bob_offset = rsin(effect->age << 7);
        motion->z.v += bob_offset << 6;
        create_mesh_fade_effect(motion, sprite);
        tile_coord_2 = motion->x.w.i;
        if (tile_coord_2 < 0) {
            tile_coord_2 += TILE_SIZE - 1;
        }
        effect->tile_x = tile_coord_2 >> TILE_SHIFT;
        tile_coord_2 = motion->y.w.i;
        effect->tile_y = (tile_coord_2 / TILE_SIZE);
        if (effect->last_tile_x == effect->tile_x && effect->last_tile_y == effect->tile_y) {
            break;
        }
        if (owner->creature.target != 0) {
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
        if (owner->creature.target != 0) {
            if (owner->creature.target_tile_x == effect->tile_x && owner->creature.target_tile_y == effect->tile_y) {
                s32 target_tile_x;
                s32 target_tile_y;
                s16 target_height;
                ObjectPosition *snapped_motion;

                snapped_motion = motion;
                target_tile_x = owner->creature.target_tile_x;
                motion->x.w.i = tile_center(target_tile_x);
                target_tile_y = owner->creature.target_tile_y;
                motion->y.w.i = tile_center(target_tile_y);
                motion->z.w.i = effect->target_z;
                create_mesh_fade_effect(snapped_motion, sprite);
                target_actor = owner->creature.target;
                target_height = target_actor->creature.ground_height; effect->spell.phase++;
                radial_emitter_target_height = target_height;
                break;
            }
        }

        x_2 = effect->tile_x;
        y_2 = effect->tile_y;
        timer = --effect->tiles_left;
        effect->last_tile_x = x_2;
        effect->last_tile_y = y_2;
        if (timer != 0) {
            s32 world_x = tile_center(effect->tile_x) & 0xFFE0;
            s32 world_y = tile_center(effect->tile_y) & 0xFFE0;
            collision = is_position_blocked_or_without_floor(world_x, world_y, effect->height.w.i);
            if (collision == 0) {
                break;
            }
        }
        effect->spell.phase = BLOCKABLE_SPELL_MISS;
        break;

    case BLOCKABLE_SPELL_IMPACT:
        ratan2(motion->velocity_x.w.i, motion->velocity_y.w.i);
        target_object = owner->creature.target;
        effect->ring = create_object_ring_effect(
            effect, motion, target_object->creature.ground_height, target_object);
        if (effect->ring == 0) {
            break;
        }
        effect->spell.phase++;
    /* fallthrough */
    case BLOCKABLE_SPELL_APPLY:
    {
        sprite->color.c.r -= sprite->color.c.r >> 2;
        sprite->color.c.g -= sprite->color.c.g >> 2;
        sprite->color.c.b -= sprite->color.c.b >> 2;
        if ((effect->ring->flags & NODE_REMOVE) == 0) {
            break;
        }
        if (owner->creature.target != 0) {
            apply_timed_status_to_target(owner->creature.target,
                          effect->spell.variant, owner);
        }
        effect->spell.phase = BLOCKABLE_SPELL_END;
        break;
    }

    case BLOCKABLE_SPELL_MISS:
    {
        s32 target_height;
        s32 height;

        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        target_height = effect->target_z << 16;
        height = motion->z.v;
        height += (target_height - height) >> 4;
        motion->z.v = height;
        sprite->color.c.r -= sprite->color.c.r >> 1;
        sprite->color.c.g -= sprite->color.c.g >> 1;
        sprite->color.c.b -= sprite->color.c.b >> 1;
        create_mesh_fade_effect(motion, sprite);
        if (sprite->color.c.r < 2) {
            effect->spell.phase++;
        }
        break;
    }

    case BLOCKABLE_SPELL_END:
        if (radial_sequence_frame_activity_count != 0) {
            break;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(effect);

    }
    radial_sequence_frame_activity_count = 0; effect->age++;
}

/* Advances the effect through color buildup, flicker, and fade, then restores the object color. */
void update_radial_color_effect(RadialColorEffectBody *effect, ObjectPosition *pos)
{
    ActorRecord *object;
    SpriteFrameState *color;
    s32 burst_index;
    SpriteColor *primary_rgb_2;
    SpriteColor *secondary_rgb_2;
    s32 neutral_level;
    s32 effect_count;
    u32 flags;
    u32 clear_effect_mask;
    ActorRecord *fade_object;

    radial_sequence_frame_activity_count++;
    switch (effect->state) {
    case 0:
        object = effect->target;
        object->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        effect->state++;

    /* fallthrough */
    case 1:
        color = NODE_HEADER(effect->target)->sprite;
        color->color.c.r--;
        if (color->color.c.r < 0x40) {
            color->color.c.r = 0x40;
        }
        color->color.c.g--;
        if (color->color.c.g < 0x40) {
            color->color.c.g = 0x40;
        }
        color->color.c.b++;
        if (color->color.c.b >= 0xC1) {
            color->color.c.b = 0xC0;
        }
        if (radial_emitter_ring_ready_flag != 0) {
            effect->state++;
        }
        break;

    case 2:
    {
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
        if (effect->timer >= 0x10) {
            effect->timer = 0xA0;
            effect->state++;
        }
        break;
    }

    case 3:
    {
        SpriteColor *random_rgb;

        radial_effect_secondary_color.c.r = (rand() % 0x3F) - 0x80;
        random_rgb = &radial_effect_secondary_color;
        random_rgb->c.g = (rand() % 0x3F) - 0x80;
        effect->timer -= last_frame_ticks;
        if (effect->timer <= 0) {
            create_quad_fragment_effects();
            effect->timer = 0x10;
            effect->state++;
        }
        break;
    }

    case 4:
        radial_effect_colors.c.r += -radial_effect_colors.c.r / effect->timer;
        primary_rgb_2 = &radial_effect_colors;
        primary_rgb_2->c.g += -primary_rgb_2->c.g / effect->timer;
        primary_rgb_2->c.b += -primary_rgb_2->c.b / effect->timer;
        radial_effect_secondary_color.c.r += -radial_effect_secondary_color.c.r / effect->timer;
        secondary_rgb_2 = &radial_effect_secondary_color;
        secondary_rgb_2->c.g += -secondary_rgb_2->c.g / effect->timer;
        secondary_rgb_2->c.b += -secondary_rgb_2->c.b / effect->timer;

        color = NODE_HEADER(effect->target)->sprite;
        neutral_level = COLOR_NEUTRAL_LEVEL;
        color->color.c.r += (neutral_level - color->color.c.r) / effect->timer;
        color->color.c.g += (neutral_level - color->color.c.g) / effect->timer;
        color->color.c.b += (neutral_level - color->color.c.b) / effect->timer;
        effect->timer--;
        if (effect->timer <= 0) {
            clear_effect_mask = ~ACTOR_NO_STATUS_TINT;
            color->color.c.r = neutral_level;
            color->color.c.g = neutral_level;
            color->color.c.b = neutral_level;
            fade_object = effect->target;
            effect_count = radial_ring_active_effect_count[0];
            flags = fade_object->creature.state_flags;
            effect_count--;
            radial_ring_active_effect_count[0] = effect_count;
            flags &= clear_effect_mask;
            fade_object->creature.state_flags = flags;
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    effect->ticks++;
}

/* Creates an object, copies three source fields to its child, and runs 16 child setup steps. */
void *create_object_ring_effect(RadialSequenceBody *controller, ObjectPosition *origin, s32 unused, ActorRecord *target)
{
    RadialColorEffectBody *body;
    ObjectNodeHeader *parent;
    s32 step;
    ObjectPosition *child;
    ObjectNodeHeader *object;
    u16 counter;

    object = allocate_list_node(NODE_SPRITE, &NODE_HEADER(controller)->next);
    if (object != 0) {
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
            create_offset_particle_emitter(child, step << 8, 0x40, -0x100, parent);
            step += 1;
        } while (step < 0x10);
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
    ObjectPosition *transition;
    ObjectNodeHeader *object;
    SpriteFrameState *object_settings;

    object = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = update_mesh_fade_color;
        register_node(object, draw_linked_segment_aligned_quads);
        transition = object->position;
        transition->x.w.i = position->x.w.i;
        transition->y.w.i = position->y.w.i;
        transition->z.w.i = position->z.w.i;
        RADIAL_LINE_END_X(transition) = ((u32)position->x.v >> 16) - ((u32)position->velocity_x.v >> 16);
        RADIAL_LINE_END_Y(transition) = ((u32)position->y.v >> 16) - ((u32)position->velocity_y.v >> 16);
        RADIAL_LINE_END_Z(transition) = ((u32)position->z.v >> 16) - ((u32)position->velocity_z.v >> 16);
        object_settings = object->sprite;
        object_settings->scale_x = source_sprite->scale_x;
        object_settings->scale_y = source_sprite->scale_y;
        object_settings->color.word = source_sprite->color.word;
        object_settings->source = source_sprite->source;
        object_settings->flags = source_sprite->flags;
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
s32 queue_glow_grid_quads(RadialColorEffectBody *unused_effect, ObjectPosition *unused_position, SpriteFrameState *unused_sprite)
{
    s32 quad_index = 0;
    PackedShadedQuadScratch *scratch = PACKED_SHADED_QUAD_SCRATCH;
    GpuContext *state = g_game_work.draw_buffer;
    void *primitive_start = state->packetCursor;

    scratch->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = primitive_start;

    /* This address is needed only by the loop's terminal writeback. */
    {
        GpuContext **state_slot = &g_game_work.draw_buffer;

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

                row_start = quad_index & ~0xF;
                quad = scratch->packet_cursor;
                scratch->packet_cursor = quad + 1;
                scratch->vertices[0].packed.xy = radial_glow_vertices[quad_index].xy.word;
                scratch->vertices[1].packed.xy = radial_glow_vertices[row_start + ((quad_index + 1) & 0xF)].xy.word;
                next_row = &radial_glow_vertices[16];
                scratch->vertices[2].packed.xy = next_row[quad_index].xy.word;
                far_next_xy = next_row[row_start + ((quad_index + 1) & 0xF)].xy.word;
                near_z = radial_glow_vertices[quad_index].z;
                scratch->vertices[0].packed.z = near_z;
                scratch->vertices[1].packed.z = near_z;
                far_index = quad_index + 16;
                far_z = radial_glow_vertices[far_index].z;

                last_corner = &scratch->vertices[3].packed.xy;
                /* BYTES: The trailing argument keeps the final corner stores after the output addresses. */
                scratch->ot_index = RotTransPers4(
                    &scratch->vertices[0].packed.xy, &scratch->vertices[1].packed.xy, &scratch->vertices[2].packed.xy, last_corner,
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

                    if ((quad_index % 32) < 16) {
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
                    SetDrawMode(draw_mode, 0, 0,
                                  GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), 0);
                    AddPrim(scratch->ordering_table + scratch->ot_index,
                                  draw_mode);
                }

                quad_index++;
            } while (quad_index < radial_glow_quad_count);
        }
        (*state_slot)->packetCursor = scratch->packet_cursor;
    }
    return 0;
}

#define COUNTER radial_sequence_frame_activity_count

/*
 * Steps the blue effect through growth, a shared-flag wait, a 16-tick delay, and a final sweep to
 * removal. May spawn a damped angular child during growth and signals radial_emitter_ring_ready_flag for effect code
 * 0x6F.
 */
void update_offset_particle_emitter(GradientLineParticleBody *effect, ObjectPosition *position, SpriteFrameState *visual) {
    u16 angle;
    s16 damped_value;
    s32 effect_param;
    s32 angle_shifted;
    ObjectNodeHeader *owner;

    COUNTER++;

    switch (effect->phase) {
    case 0:
        visual->depth_bias += 0x80;
        if (visual->depth_bias > 0x100) {
            visual->depth_bias = 0x100;
            if (effect->slot < 0x61) {
                damped_value = effect->radius;
                angle = effect->height_offset;
                effect_param = effect->angle;
                damped_value -= damped_value >> 3;
                effect->radius = damped_value;
                angle += 0x80;
                owner = NODE_HEADER(effect);
                effect->height_offset = angle;
                angle_shifted = angle << 16;
                create_offset_particle_emitter(position, effect_param, effect->radius,
                              angle_shifted >> 16, owner);
            }
            effect->phase++;
            if (effect->slot == 0x6F) {
                radial_emitter_ring_ready_flag = 1;
            }
        }
        break;
    case 1:
        if (radial_emitter_ring_ready_flag != 0) {
            visual->depth_bias = -0x100;
            effect->delay = 0x10;
            effect->phase++;
        }
        break;
    case 2:
        effect->delay--;
        if (effect->delay > 0) {
            break;
        }
        effect->phase++;
                        /* fall through */
    case 3:
        visual->depth_bias += 0x80;
        if (visual->depth_bias >= 0) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    default:
        break;
    }
    visual->color.c.r = 0x20;
    visual->color.c.g = 0x40;
    visual->color.c.b = 0xE0;
}
extern s32 RotTransPers(void *, void *, void *, void *);

/*
 * Walks the linked nodes and interpolates one line endpoint according to the signed blend, saving
 * extended positive-blend points into radial_glow_vertices. Projects the endpoints and queues a
 * half-brightness gradient line and draw mode at their average depth when it is below 0x1E0.
 */
s32 queue_shaded_line_chain(GradientLineParticleBody *first_owner, ObjectPosition *position, SpriteFrameState *sprite)
{
    GpuContext *render_data = g_game_work.draw_buffer;
    GradientLineParticleBody *owner = first_owner;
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
    GpuContext **render_state = &g_game_work.draw_buffer;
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
            scratch->sort_depth = RotTransPers(&scratch->position, &line_packet->xy0, &scratch->depth_cue, &scratch->gte_flag);
            scratch->position.vx =
                RADIAL_LINE_END_X(points) +
                (((points->x.w.i - RADIAL_LINE_END_X(points)) * line->depth_bias) >> 8);
            scratch->position.vy =
                RADIAL_LINE_END_Y(points) +
                (((points->y.w.i - RADIAL_LINE_END_Y(points)) * line->depth_bias) >> 8);
            scratch->position.vz =
                RADIAL_LINE_END_Z(points) +
                (((points->z.w.i - RADIAL_LINE_END_Z(points)) * line->depth_bias) >> 8);
            point_index = owner->slot + 0x10;
            if (radial_glow_quad_count < point_index) {
                RotatingQuadVertex *point_table = radial_glow_vertices;
                s32 table_index;
                u16 coord;
                point_table[point_index].xy.parts.x = scratch->position.vx;
                table_index = owner->slot;
                coord = scratch->position.vy;
                table_index += 0x10;
                point_table[table_index].xy.parts.y = coord;
                table_index = owner->slot;
                coord = scratch->position.vz;
                table_index += 0x10;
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
            scratch->sort_depth = RotTransPers(&scratch->position, &line_packet->xy0, &scratch->depth_cue, &scratch->gte_flag);
            scratch->position.vx = points->x.w.i;
            scratch->position.vy = points->y.w.i;
            scratch->position.vz = points->z.w.i;
        }
        avg_depth = scratch->sort_depth + RotTransPers(&scratch->position, &line_packet->xy1, &scratch->depth_cue,
            &scratch->gte_flag);
        avg_depth >>= 1;
        scratch->sort_depth = avg_depth;
        if ((u32) avg_depth < GPU_ORDER_DEPTH_LIMIT) {
            packet = line_packet;
            packet->tag.len = (color_word = line->color.word, 4);
            packet->color0.word = color_word;
            red_blue = packet->color0.c.r;
            packet->color0.c.code = GPU_LINE_G2 | GPU_CODE_SEMI_TRANS;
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
            SetDrawMode(draw_mode, 0, 0, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, 0);
            AddPrim(scratch->ordering_table + scratch->sort_depth, draw_mode);
        }
        next_node = NODE_HEADER(owner)->chain_next;
        if (next_node != 0) {
            owner = NODE_BODY(next_node);
            points = next_node->position;
            line = next_node->sprite;
            continue;
        }
        break;
    }
    (*render_state)->packetCursor = scratch->packet_cursor;
    return 0;
}

s32 rcos(s32);

/* The three velocity fields store the line endpoint at the origin.
 * Copy it into the current and following rows of the glow grid. */
void *create_offset_particle_emitter(ObjectPosition *origin, s16 angle, s16 radius, s16 height_offset, ObjectNodeHeader *parent) {
    s16 height;
    s16 slot;
    ObjectPosition *line;
    ObjectNodeHeader *object;
    GradientLineParticleBody *body;
    u32 *color;

    object = allocate_list_node(NODE_SPRITE | NODE_EVICTABLE, &parent->next);
    if (object != NULL) {
        object->update_callback = update_offset_particle_emitter;
        register_node(object, queue_shaded_line_chain);
        line = object->position;
        line->x.w.i = origin->x.w.i + ((rcos(angle) * radius) >> 0xF);
        line->y.w.i = origin->y.w.i + ((rsin(angle) * radius) >> 0xF);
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
        body = (void *)0xE04020;
        *color = (u32)body;
        slot = radial_glow_quad_count;
        body = NODE_BODY(object);
        body->angle = angle;
        body->height_offset = height_offset;
        body->radius = radius;
        body->slot = slot;
        if (slot < 0x71) {
            radial_glow_vertices[slot + 0x10].xy.parts.x = radial_glow_vertices[slot].xy.parts.x = RADIAL_LINE_END_X(line);
            radial_glow_vertices[slot + 0x10].xy.parts.y = radial_glow_vertices[slot].xy.parts.y = RADIAL_LINE_END_Y(line);
            radial_glow_vertices[slot + 0x10].z = radial_glow_vertices[slot].z = RADIAL_LINE_END_Z(line);
            radial_glow_quad_count = slot + 1;
        }
    }
    return object;
}

/*
 * Integrates velocity with X/Y damping and Z acceleration 0x4000, fades each color channel by one
 * quarter, and advances animation. Flags removal when the signed 16-bit lifetime expires.
 */
void update_falling_fading_sprite(FallingFadingSpriteBody *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s16 *counter = &radial_sequence_frame_activity_count;
    u8 red;
    u8 green;
    u8 blue;

    counter[0]++;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v -= motion->velocity_x.v >> 3;
    motion->velocity_y.v -= motion->velocity_y.v >> 3;
    motion->velocity_z.v += WORLD_UNITS(1) / 4;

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

struct Dst;
struct Elem;

/* Create a falling, fading sprite effect at the given position with a small random initial vertical speed. */
void create_falling_fading_sprite(s16 x, s16 y, s16 z) {
    ObjectPosition *transform;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    FallingFadingSpriteBody *body;

    effect = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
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
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        body = NODE_BODY(effect);
        body->ticks_left = 0x10;
    }
}

extern void PushMatrix(void);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern void RotMatrix(void *, void *);

/* Rotate and move an effect quad, fade its colors, and flag it when its lifetime ends. */
void update_rotating_quad_effect(RadialQuadBody *effect, ObjectPosition *motion_data, SpriteFrameState *sprite)
{
    u16 angles[3];
    s32 matrix[8];
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    s32 origin_z;
    u16 vertex_z;
    u16 update_count;
    u16 relative_z;
    s16 ticks_left;
    s32 ticks_test;

    scratch->vertices[0].vx = effect->vertices[0].xy.parts.x - motion_data->x.w.i;
    scratch->vertices[1].vx = effect->vertices[1].xy.parts.x - motion_data->x.w.i;
    scratch->vertices[2].vx = effect->vertices[2].xy.parts.x - motion_data->x.w.i;
    scratch->vertices[3].vx = effect->vertices[3].xy.parts.x - motion_data->x.w.i;
    scratch->vertices[0].vy = effect->vertices[0].xy.parts.y - motion_data->y.w.i;
    scratch->vertices[1].vy = effect->vertices[1].xy.parts.y - motion_data->y.w.i;
    scratch->vertices[2].vy = effect->vertices[2].xy.parts.y - motion_data->y.w.i;
    scratch->vertices[3].vy = effect->vertices[3].xy.parts.y - motion_data->y.w.i;
    scratch->vertices[0].vz = effect->vertices[0].z - motion_data->z.w.i;
    scratch->vertices[1].vz = effect->vertices[1].z - motion_data->z.w.i;

    update_count = radial_sequence_frame_activity_count;
    vertex_z = effect->vertices[2].z;
    origin_z = (u16)motion_data->z.w.i;
    update_count++;
    relative_z = vertex_z - origin_z;
    radial_sequence_frame_activity_count = update_count;
    scratch->vertices[2].vz = relative_z;
    scratch->vertices[3].vz = effect->vertices[3].z - motion_data->z.w.i;
    PushMatrix();

    angles[0] = sprite->angle_x;
    angles[1] = sprite->angle_y;
    angles[2] = 0;
    matrix[7] = 0;
    matrix[6] = 0;
    matrix[5] = 0;
    RotMatrix(angles, matrix);
    SetTransMatrix(matrix);
    SetRotMatrix(matrix);

    RotTransSV(&scratch->vertices[0], &scratch->rotated[0].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[1], &scratch->rotated[1].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[2], &scratch->rotated[2].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[3], &scratch->rotated[3].vector, &scratch->gte_flag);
    PopMatrix();

    motion_data->x.v = motion_data->x.v + motion_data->velocity_x.v;
    motion_data->y.v = motion_data->y.v + motion_data->velocity_y.v;
    motion_data->z.v = motion_data->z.v + motion_data->velocity_z.v;

    effect->vertices[0].xy.parts.x = scratch->rotated[0].vector.vx + motion_data->x.w.i;
    effect->vertices[1].xy.parts.x = scratch->rotated[1].vector.vx + motion_data->x.w.i;
    effect->vertices[2].xy.parts.x = scratch->rotated[2].vector.vx + motion_data->x.w.i;
    effect->vertices[3].xy.parts.x = scratch->rotated[3].vector.vx + motion_data->x.w.i;
    effect->vertices[0].xy.parts.y = scratch->rotated[0].vector.vy + motion_data->y.w.i;
    effect->vertices[1].xy.parts.y = scratch->rotated[1].vector.vy + motion_data->y.w.i;
    effect->vertices[2].xy.parts.y = scratch->rotated[2].vector.vy + motion_data->y.w.i;
    effect->vertices[3].xy.parts.y = scratch->rotated[3].vector.vy + motion_data->y.w.i;
    effect->vertices[0].z = scratch->rotated[0].vector.vz + motion_data->z.w.i;

    effect->vertices[1].z = scratch->rotated[1].vector.vz + motion_data->z.w.i;
    effect->vertices[2].z = scratch->rotated[2].vector.vz + motion_data->z.w.i;
    effect->vertices[3].z = scratch->rotated[3].vector.vz + motion_data->z.w.i;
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
    GpuContext **render_states = &g_game_work.draw_buffer;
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

    render_state = render_states[0];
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
                              &scratch->vertices[2].vector, &scratch->vertices[3].vector,
                              &packet->x0, &packet->x1,
                              &packet->x2, &packet->x3,
                              &scratch->depth_cue, &scratch->gte_flag) - 8;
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
            packet->code = packet->code | GPU_CODE_SEMI_TRANS;
            AddPrim(scratch->ordering_table +
                          scratch->ot_index, packet);
            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, 0,
                          GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), 0);
            AddPrim(scratch->ordering_table +
                          scratch->ot_index, mode_packet);
        }
        next_node = NODE_HEADER(quad)->chain_next;
        if (next_node == 0) {
            break;
        }
        quad = NODE_BODY(next_node);
    } while (1);
    render_states[0]->packetCursor =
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
        fragment = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
        if (fragment != NULL) {
            fragment->update_callback = update_rotating_quad_effect;
            register_node(fragment, queue_linked_shaded_quads);

            row_start = quad_index & ~0xF;
            next_column = (quad_index + 1) & 0xF;
            upper_right = &vertices[row_start + next_column];
            lower_left = vertices + (u32)(quad_index + 0x10);

            motion = fragment->position;
            center_x = ((s16)vertices[quad_index].xy.parts.x + (s16)upper_right->xy.parts.x + (s16)lower_left->xy.parts.x +
                        (s16)(lower_right = &vertices[row_start + 16 + next_column])->xy.parts.x) >> 2;
            center_y = ((s16)vertices[quad_index].xy.parts.y + (s16)upper_right->xy.parts.y + (s16)lower_left->xy.parts.y + (s16)lower_right->xy.parts.y) >> 2;
            center_z = (vertices[quad_index].z + upper_right->z + lower_left->z + lower_right->z) >> 2;
            motion->x.w.i = center_x;
            motion->y.w.i = center_y;
            motion->z.w.i = center_z;

            motion->velocity_x.v = ((rand() & 0xF) - 8) << 0x10;
            motion->velocity_y.v = ((rand() & 0xF) - 8) << 0x10;
            motion->velocity_z.v = ((rand() & 0xF) - 8) << 0x10;

            angles = fragment->sprite;
            angles->angle_x = (rand() & 0x1FF) - 0x100;
            angles->angle_y = (rand() & 0x1FF) - 0x100;

            quad = NODE_BODY(fragment);
            quad->frames_left = 0x20;
            quad->vertices[0].xy.word = vertices[quad_index].xy.word;
            quad->vertices[0].z = vertices[quad_index].z;
            quad->vertices[1].xy.word = upper_right->xy.word;
            quad->vertices[1].z = upper_right->z;
            quad->vertices[2].xy.word = (radial_glow_vertices + 16)[quad_index].xy.word;
            quad->vertices[2].z = lower_left->z;
            quad->vertices[3].xy.word = (radial_glow_vertices + 16)[row_start + next_column].xy.word;
            quad->vertices[3].z = lower_right->z;


            if ((quad_index % 32) < 0x10) {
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
void apply_timed_status_to_target(ActorRecord *target, s32 value, ActorRecord *source) {
    u8 pinnedValue = value;
    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WATER, source) == 0) {
        u32 scaledLowByte = pinnedValue;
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
