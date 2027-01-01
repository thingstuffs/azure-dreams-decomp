#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
/* Visible shaded quad and point rendering, jittered sprites, and timed emission sequences. */
#include "dungeon/spell/blizzard_sword.h"
#include "shared/dungeon_effect_views.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/memory.h"
#include "slus.h"
#include "shared/object_flags.h"
#include "dungeon/system.h"
#include "shared/game_work.h"
#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/dungeon_moving_views.h"
#include "shared/slus_callbacks.h"
#include "shared/entity_height_offsets.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "sdk/rand.h"
#include "dungeon/effect.h"

void (*const blizzard_sword_entry)(FadingSpriteSequenceBody *, ObjectPosition *,
                                   SpriteFrameState *) = update_blizzard_sword_spell;

typedef s32 (*FadingSequenceDrawCallback)(FadingSequenceChildBody *record, ObjectPosition *transform,
                                          SpriteFrameState *sprite);

/* Project and enqueue a shaded quad if its depth and screen bounds are visible. */
void project_and_queue_visible_shaded_quad(FadingSequenceChildBody *quad, ObjectPosition *position,
                                           SpriteFrameState *sprite, s16 depth_bias) {
    GpuContext *render_context;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *mode;
    ProjectedShadedQuad *packet;
    SpritePartTexture *texture;
    s32 depth;
    u16 draw_flags;
    u8 primitive_code;
    GameWork *game_work = &g_game_work;
    MATRIX matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = sprite->source;
    scratch->render_flags = sprite->flags;

    mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = mode + 1;
    SetDrawMode(mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0) & 0xFFFF, NULL);
    addPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], mode);

    render_context = g_game_work.draw_buffer;
    packet = render_context->packetCursor;
    render_context->packetCursor = packet + 1;

    scratch->vertices[0].vx = quad->vertices[0].x;
    scratch->vertices[1].vx = quad->vertices[1].x;
    scratch->vertices[2].vx = quad->vertices[2].x;
    scratch->vertices[3].vx = quad->vertices[3].x;
    scratch->vertices[0].vy = quad->vertices[0].y;
    scratch->vertices[1].vy = quad->vertices[1].y;
    scratch->vertices[2].vy = quad->vertices[2].y;
    scratch->vertices[3].vy = quad->vertices[3].y;
    scratch->vertices[0].vz = quad->vertices[0].z;
    scratch->vertices[1].vz = quad->vertices[1].z;
    scratch->vertices[2].vz = quad->vertices[2].z;
    scratch->vertices[3].vz = quad->vertices[3].z;

    depth = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                        &packet->xy0.word, &packet->xy1.word, &packet->xy2.word, &packet->xy3.word, &scratch->depth_cue,
                        &scratch->gte_flag) -
            depth_bias - 6;
    scratch->ot_index = depth;

    if ((u32)depth < GPU_ORDER_DEPTH_COUNT) {
        if ((((u16)(packet->xy0.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy0.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy1.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy1.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy2.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy2.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy3.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy3.parts.y + 0x20) < 0x121))) {
            sprite->flags &= ~SPRITE_OFFSCREEN;
            primitive_code = texture->code;
            sprite->color.c.cd = primitive_code;
            draw_flags = scratch->render_flags;
            if (draw_flags & SPRITE_SET_SEMI_TRANS) {
                sprite->color.c.cd = (draw_flags & SPRITE_SEMI_TRANS) ? (primitive_code | GPU_CODE_SEMI_TRANS)
                                                                      : (primitive_code & ~GPU_CODE_SEMI_TRANS);
            }

            packet->color0.word = quad->colors[0].word;
            packet->color1.word = quad->colors[1].word;
            packet->color2.word = quad->colors[2].word;
            packet->color3.word = quad->colors[3].word;
            setlen(packet, GPU_POLY_G4_LENGTH);
            packet->color0.c.cd = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode = game_work->draw_buffer->packetCursor;
            game_work->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, NULL);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }

    PopMatrix();
}

/* Draw each linked record with zero depth bias; the next record is chained through each header's
 * chain_next link, and its node supplies the transform and object pointers. */
s32 draw_linked_records_zero_depth_bias(FadingSequenceChildBody *quad, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    ObjectNodeHeader *node;

    for (;;) {
        project_and_queue_visible_shaded_quad(quad, position, sprite, 0);
        node = NODE_HEADER(quad)->chain_next;
        if (node == NULL) {
            return 0;
        }
        quad = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
}

/* Complete callable clone in selector 59. */

/* Position the point is projected from: three 4-byte slots, only the second halfword of each is used. */

/* Draws a chain of points as single additive pixels, each in its own colour scaled by its scale over its scale_max. */
s32 project_scaled_colored_point(FallingPointEffectBody *body, ObjectPosition *position,
                                 SpriteFrameState *unused_sprite) {
    GpuContext **draw_buffer_slot;
    SpriteQuadScratch *scratch;
    GpuContext *render_state;
    PointPacket *packet;
    DR_MODE *mode_packet;
    ObjectNodeHeader *node;
    u8 blue;
    u32 depth_index;

    render_state = g_game_work.draw_buffer;
    draw_buffer_slot = &g_game_work.draw_buffer;
    scratch = SPRITE_SCRATCH;
    scratch->packet_cursor = render_state->packetCursor;
    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    do {
        packet = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = packet + 1;

        depth_index = RotTransPers(&scratch->position, &packet->xy, &scratch->depth_cue, &scratch->gte_flag);
        scratch->sort_depth = depth_index;
        if (depth_index < GPU_ORDER_DEPTH_LIMIT) {
            packet->color.word = body->color;
            packet->color.c.r = (packet->color.c.r * body->scale) / body->scale_max;
            packet->color.c.g = (packet->color.c.g * body->scale) / body->scale_max;
            blue = (packet->color.c.b * body->scale) / body->scale_max;
            setlen(packet, GPU_TILE_1_LENGTH);
            packet->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            packet->color.c.b = blue;

            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, NULL);

            addPrim(&scratch->ordering_table[scratch->sort_depth], mode_packet);
        }

        node = NODE_HEADER(body)->chain_next;
        body = NODE_BODY(node);
        if (node == NULL) {
            break;
        }
        position = node->position;
    } while (1);
    (*draw_buffer_slot)->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Complete callable clone in selector 59. */

/* Step down while the height sampled from Z + 2 exceeds Z, even if the sample is the no-floor value. Remove the
 * point when its brightness runs out. */
void fall_and_fade_quad_point(FallingPointEffectBody *body, ObjectPosition *position) {
    fading_quad_effect_updated = 1;
    if (position->z.w.i <
        sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i + 2)) {
        position->z.v += body->height_step;
    }

    body->scale -= 4;
    if (body->scale <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Complete callable clone in selector 59. */

/* Spawn a fading point at the parent's offset with -16 to +15 units of jitter per axis and a random downward step. */
void spawn_falling_quad_point(
    ObjectNodeHeader *parent,
    s32 direction,
    s32 color,
    s16 intensity,
    s16 x_offset,
    s16 y_offset,
    s16 z_offset) {
    ObjectNodeHeader *effect;
    FallingPointEffectBody *body;
    u16 jitter;
    u16 effect_pos;

    effect = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != NULL) {
        effect->update_callback = fall_and_fade_quad_point;
        jitter = rand() & 0x1F;
        effect_pos = parent->position->x.w.i + jitter;
        effect_pos += x_offset - 0x10;
        effect->position->x.w.i = effect_pos;

        jitter = rand() & 0x1F;
        effect_pos = parent->position->y.w.i + jitter;
        effect_pos += y_offset - 0x10;
        effect->position->y.w.i = effect_pos;

        jitter = rand() & 0x1F;
        body = NODE_BODY(effect);
        effect_pos = parent->position->z.w.i + jitter;
        effect_pos += z_offset - 0x10;
        effect->position->z.w.i = effect_pos;
        body->direction = direction;
        body->scale = intensity;
        body->scale_max = intensity;
        register_node(effect, project_scaled_colored_point);
        body->height_step = rand() + 0x10000;
        body->color = color;
    }
}

/* Decrement the timer, fade the sprite colour, follow the base position, and flag removal at zero. */
void follow_origin_and_fade_sprite(OriginFollowingFadeSpriteBody *body, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    s32 brightness;
    s16 ticks_left;
    ObjectPosition *base_position;

    ticks_left = body->ticks_remaining - 1;
    brightness = (ticks_left * COLOR_NEUTRAL_LEVEL) / body->fade_divisor;
    fading_quad_effect_updated = 1;
    body->ticks_remaining = ticks_left;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;

    base_position = body->base_position;
    position->x.w.i = body->offset_x;
    position->y.w.i = body->offset_y;
    position->z.w.i = body->offset_z;
    position->x.w.i += base_position->x.w.i;
    position->y.w.i += base_position->y.w.i;
    position->z.w.i += base_position->z.w.i;

    if (body->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Moves the sprite, animates it every second tick and fades it to black with its timer; then removes it. */
void update_fading_quad_effect(QuarterColorFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 intensity;

    fading_quad_effect_updated = 1;
    effect->timer--;
    effect->animation_ticks++;
    if (effect->animation_ticks == 2) {
        effect->animation_ticks = 0;
        advance_sprite_animation_and_textures(sprite);
    }
    intensity = (effect->timer << 7) / effect->divisor;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    position->z.v += position->velocity_z.v;
    if (effect->timer <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Advance the fade, scale four vertex colors, and flag completion when the timer expires. */
void fade_timed_quad_vertices(FadingSequenceChildBody *fade) {
    s32 vertex_index;
    s16 ticks_left;

    vertex_index = 0;
    fading_quad_effect_updated = 1;
    ticks_left = --fade->ticks_left;
    for (; vertex_index < 4; vertex_index++) {
        fade->colors[vertex_index].c.r =
            fade->initial_colors[vertex_index].c.r * fade->ticks_left /
            fade->duration;
        fade->colors[vertex_index].c.g =
            fade->initial_colors[vertex_index].c.g * fade->ticks_left /
            fade->duration;
        fade->colors[vertex_index].c.b =
            fade->initial_colors[vertex_index].c.b * fade->ticks_left /
            fade->duration;
    }
    if (fade->ticks_left <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}

/* Fade and rotate the sprite, shift its part left one unit per tick and remove it at zero. */
void fade_and_spin_sprite_until_expired(FadingSequenceChildBody *fade, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite) {
    s32 intensity;
    s16 ticks_left;

    ticks_left = fade->ticks_left - 1;
    intensity = ((ticks_left << 16) >> 9) / fade->duration;
    fading_quad_effect_updated = 1;
    fade->ticks_left = ticks_left;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    fade->sprite_source.offset_x--;
    sprite->angle_z += fade->angle_step;
    if (fade->ticks_left <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}

/* Rotate the sprite and pulse its brightness twice in the final 20 ticks, then remove it. */
void pulse_timed_visual_brightness(FadingSequenceChildBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    s32 ticks_left;
    u16 brightness;
    u16 node_flags;

    fading_quad_effect_updated = 1;
    ticks_left = --effect->ticks_left;
    if ((u32)ticks_left < 20U) {
        switch (ticks_left) {
        case 0:
        case 9:
        case 10:
        case 19:
            brightness = 0x20;
            break;
        case 1:
        case 8:
        case 11:
        case 18:
            brightness = 0x35;
            break;
        case 2:
        case 7:
        case 12:
        case 17:
            brightness = 0x50;
            break;
        case 3:
        case 6:
        case 13:
        case 16:
            brightness = 0x65;
            break;
        case 4:
        case 5:
        case 14:
        case 15:
            brightness = COLOR_NEUTRAL_LEVEL;
            break;
        }
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    }
    sprite->angle_z += 400;
    if (effect->ticks_left > 0) {
        return;
    }
    node_flags = NODE_HEADER(effect)->flags | NODE_REMOVE;
    NODE_HEADER(effect)->flags = node_flags;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

/* Spawn a sprite at the saved origin plus the given offsets and -7 to +8 units of jitter per axis. It falls two
 * units per tick and fades over 20 ticks. */
void create_fading_jittered_sprite(FadingSpriteSequenceBody *sequence, ObjectPosition *unused_position,
                                   SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z) {
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    QuarterColorFadeBody *body;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        body->timer = 20;
        body->divisor = 20;
        object->update_callback = update_fading_quad_effect;
        register_node(object, project_sprite_chain);
        sprite = object->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = object->position;
        position->x.w.i = offset_x;
        position->y.w.i = offset_y;
        position->z.w.i = offset_z;
        position->x.w.i += sequence->origin_x;
        position->y.w.i += sequence->origin_y;
        position->z.w.i += sequence->origin_z;
        position->x.w.i += (rand() & 0xF) - 7;
        position->y.w.i += (rand() & 0xF) - 7;
        position->z.w.i += (rand() & 0xF) - 7;
        position->velocity_z.v = WORLD_UNITS(2);
        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(DUNGEON_PARTICLE_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, fading_sprite_entries, 0);
    }
}

/* Create a half-size sprite that follows the origin at a fixed, randomly jittered offset and fades over 30 ticks. */
void create_origin_following_fade_sprite(FadingSpriteSequenceBody *unused_0, ObjectPosition *origin,
                                         SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z) {
    u16 jittered_x;
    u16 coord;
    s32 random_value;
    SpriteFrameState *render_data;
    OriginFollowingFadeSpriteBody *effect_state;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->ticks_remaining = 30;
        effect_state->fade_divisor = 30;
        effect_state->offset_x = offset_x;
        effect_state->offset_y = offset_y;
        effect_state->offset_z = offset_z;
        effect_state->base_position = origin;
        effect->update_callback = follow_origin_and_fade_sprite;
        register_node(effect, project_sprite_chain);
        render_data = effect->sprite;
        render_data->tpage_abr = BLEND_ADD;
        render_data->depth_bias = 6;
        render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = effect->position;
        random_value = rand();
        coord = effect_state->offset_x;
        coord -= 0x10;
        effect_state->offset_x = coord + (random_value & 0x1F);
        random_value = rand();
        coord = effect_state->offset_y;
        coord -= 0x10;
        effect_state->offset_y = coord + (random_value & 0x1F);
        random_value = rand();
        coord = effect_state->offset_z;
        jittered_x = effect_state->offset_x;
        coord -= 0x10;
        effect_state->offset_z = coord + (random_value & 0x1F);
        position->x.w.i = jittered_x;
        position->y.w.i = effect_state->offset_y;
        position->z.w.i = effect_state->offset_z;
        position->x.w.i += origin->x.w.i;
        position->y.w.i += origin->y.w.i;
        position->z.w.i += origin->z.w.i;
        render_data = effect->sprite;
        render_data->scale_x = render_data->scale_y = ONE / 2;
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        memcpy(effect_state->sprite_source, origin_following_fade_sprite_source, sizeof(effect_state->sprite_source));
        render_data->source = effect_state->sprite_source;
    }
}

/* spell.phase of the spell. */
enum FadingSequencePhase {
    FADING_SEQUENCE_BEGIN = 0,
    FADING_SEQUENCE_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    FADING_SEQUENCE_CAST = 2, /* create the parts of the effect in 33 ticks */
    /* Create fading sprites that follow the target. Wait 17 ticks, skipping the remaining wait if the player is off
     * screen. */
    FADING_SEQUENCE_AT_TARGET = 3,
    FADING_SEQUENCE_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

#define COPY_BLIZZARD_POINT(dst, src) { \
    (dst).x = (src).x; \
    (dst).y = (src).y; \
    (dst).z = (src).z; \
}

#define SET_BLIZZARD_STRIP(quad, points, first) { \
    COPY_BLIZZARD_POINT((quad)->vertices[0], (points)[(first) + 2]); \
    COPY_BLIZZARD_POINT((quad)->vertices[1], (points)[(first)]); \
    COPY_BLIZZARD_POINT((quad)->vertices[2], (points)[(first) + 3]); \
    COPY_BLIZZARD_POINT((quad)->vertices[3], (points)[(first) + 1]); \
}

/* Advance the effect sequence, spawning sprites and particles along its sampled path. */
void update_blizzard_sword_spell(FadingSpriteSequenceBody *effect, ObjectPosition *effect_position,
                                 SpriteFrameState *effect_sprite) {
    ObjectPosition *position;
    FadingSequenceChildBody *child_body;
    ObjectNodeHeader *effect_obj;
    u32 light_color;
    u32 light_color_2;
    u32 dark_color;
    ActorRecord *player;
    u16 heading;
    s32 step;
    s32 segment;
    effect->frame_count++;
    switch (effect->spell.phase) {
    case FADING_SEQUENCE_BEGIN:
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = NULL;
        primary_actor_record->action_timer = 20;
        reference_tile_object.depth_bias = 6;
        effect->spell.phase++;
        effect->origin_x = view_reference_entity.x.w.i;
        effect->origin_y = view_reference_entity.y.w.i;
        effect->origin_z = view_reference_entity.z.w.i;
        fading_quad_effect_updated = 1;
    /* fallthrough */
    case FADING_SEQUENCE_WAIT_RELEASE:
        if ((*effect->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        player = primary_actor_record;
        effect->countdown = 33;
        player->action_data.halves.high--;
        player->tail.player.attack_spell_id = effect->spell.spell_id;
        heading = primary_actor_record->creature.facing;
        effect->spell.phase++;
        effect->frame_count = 0;
        effect->direction = FACING_DIRECTION(heading);
        return;

    case FADING_SEQUENCE_CAST:
        effect->countdown--;
        if (effect->countdown <= 0) {
            effect->countdown = 16;
            effect->spell.phase++;
            return;
        }
        if (effect->countdown == 26) {
            if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            } else {
                play_sound_if_enabled(AUDIO_RESUME_CD);
            }
        }

        if (effect->countdown >= 5 && effect->countdown <= 23) {
            if (get_sprite_attachment_vector(
                    reference_tile_object.source, &reference_tile_object,
                    (SVECTOR *)&effect->attachment, 0) != NULL) {
                for (step = 0; step < 2; step++) {
                    spawn_falling_quad_point(NODE_HEADER(primary_actor_record), 0,
                                             0xE04040, (rand() & 0x3F) | 0x40,
                                             effect->attachment.x,
                                             effect->attachment.y,
                                             effect->attachment.z);
                }
            }
        }

        if (effect->countdown == 24) {
            if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object,
                                             (SVECTOR *)&effect->attachment, 0) != NULL) {
                SpriteFrameState *sprite;
                ObjectPosition *world_pos;

                effect_obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (effect_obj != NULL) {
                    child_body = NODE_BODY(effect_obj);
                    child_body->ticks_left = 20;
                    child_body->duration = 20;
                    effect_obj->update_callback = pulse_timed_visual_brightness;
                    register_node(effect_obj, project_sprite_chain);
                    sprite = effect_obj->sprite;
                    world_pos = &view_reference_entity;
                    sprite->tpage_abr = BLEND_ADD_QUARTER;
                    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    position = effect_obj->position;
                    position->x.w.i = effect->attachment.x +
                                      world_pos->x.w.i;
                    position->y.w.i = effect->attachment.y +
                                      world_pos->y.w.i;
                    position->z.w.i = effect->attachment.z +
                                      world_pos->z.w.i;
                    sprite = effect_obj->sprite;
                    sprite->scale_x = sprite->scale_y = ONE;
                    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x20;
                    child_body->sprite_source = fading_sprite_sequence_source;
                    sprite->source = &child_body->sprite_source;
                }
            }
        }

        if (effect->countdown >= 10) {
            return;
        }
        if (effect->countdown >= 6) {
            return;
        }
        if (effect->countdown == 3) {
            return;
        }
        segment = effect->countdown == 4;
        if (effect->countdown == 2) {
            segment = 2;
        }
        if (effect->countdown == 1) {
            segment = 3;
        }
        if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object,
                                         (SVECTOR *)&effect->attachment, 0) != NULL) {
            if (effect->countdown == 1) {
                effect->attachment.z = -12;
            }
            effect->points[segment * 2].x =
                effect->attachment.x / 2 + (view_reference_entity.x.w.i - effect->origin_x) / 2;
            effect->points[segment * 2].y =
                effect->attachment.y / 2 + (view_reference_entity.y.w.i - effect->origin_y) / 2;
            effect->points[segment * 2].z =
                effect->attachment.z / 2 + (view_reference_entity.z.w.i - effect->origin_z) / 2;
            effect->points[segment * 2 + 1].x =
                effect->attachment.x / 4 + (view_reference_entity.x.w.i - effect->origin_x) / 2;
            effect->points[segment * 2 + 1].y =
                effect->attachment.y / 4 + (view_reference_entity.y.w.i - effect->origin_y) / 2;
            effect->points[segment * 2 + 1].z =
                effect->attachment.z / 4 + (view_reference_entity.z.w.i - effect->origin_z) / 2;
        }

        if (effect->countdown == 4) {
            FadingSequenceChildBody *quad;
            effect_obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            quad = NODE_BODY(effect_obj);
            if (effect_obj != NULL) {
                SpriteFrameState *sprite;
                light_color_2 = 0x00E0E0E0;
                dark_color = 0x00804020;
                quad->initial_colors[0].word = light_color_2;
                quad->initial_colors[3].word = quad->initial_colors[2].word = dark_color;
                quad->initial_colors[1].word = light_color_2;
                quad->ticks_left = 20;
                quad->duration = 20;
                quad->colors[0].word = quad->initial_colors[0].word;
                quad->colors[1].word = quad->initial_colors[1].word;
                quad->colors[2].word = quad->initial_colors[2].word;
                quad->colors[3].word = quad->initial_colors[3].word;
                effect_obj->update_callback = fade_timed_quad_vertices;
                register_node(effect_obj, draw_linked_records_zero_depth_bias);
                sprite = effect_obj->sprite;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                SET_BLIZZARD_STRIP(quad, effect->points, 0);
                position = effect_obj->position;
                position->x.w.i = effect->origin_x;
                position->y.w.i = effect->origin_y;
                position->z.w.i = effect->origin_z;
                sprite = effect_obj->sprite;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                quad->sprite_source = visible_quad_payload_template;
                sprite->source = &quad->sprite_source;
            }
        }
        if (effect->countdown == 2) {
            FadingSequenceChildBody *quad;
            effect_obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            quad = NODE_BODY(effect_obj);
            if (effect_obj != NULL) {
                SpriteFrameState *sprite;
                light_color = 0x00E0E0E0;
                dark_color = 0x00804020;
                quad->initial_colors[0].word = 0xE0E0E0;
                quad->initial_colors[3].word = quad->initial_colors[2].word = 0x804020;
                quad->initial_colors[1].word = 0xE0E0E0;
                quad->ticks_left = 20;
                quad->duration = 20;
                quad->colors[0].word = quad->initial_colors[0].word;
                quad->colors[1].word = quad->initial_colors[1].word;
                quad->colors[2].word = quad->initial_colors[2].word;
                quad->colors[3].word = quad->initial_colors[3].word;
                effect_obj->update_callback = fade_timed_quad_vertices;
                register_node(effect_obj, draw_linked_records_zero_depth_bias);
                sprite = effect_obj->sprite;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                SET_BLIZZARD_STRIP(quad, effect->points, 2);
                position = effect_obj->position;
                position->x.w.i = effect->origin_x;
                position->y.w.i = effect->origin_y;
                position->z.w.i = effect->origin_z;
                sprite = effect_obj->sprite;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                quad->sprite_source = visible_quad_payload_template;
                sprite->source = &quad->sprite_source;
            }
        }
        if (effect->countdown == 1) {
            effect_obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (effect_obj != NULL) {
                SpriteFrameState *sprite;
                child_body = NODE_BODY(effect_obj);
                light_color = 0x00E0E0E0;
                dark_color = 0x00804020;
                child_body->initial_colors[0].word = 0xE0E0E0;
                child_body->initial_colors[3].word = child_body->initial_colors[2].word = 0x804020;
                child_body->initial_colors[1].word = 0xE0E0E0;
                child_body->ticks_left = 20;
                child_body->duration = 20;
                child_body->colors[0].word = child_body->initial_colors[0].word;
                child_body->colors[1].word = child_body->initial_colors[1].word;
                child_body->colors[2].word = child_body->initial_colors[2].word;
                child_body->colors[3].word = child_body->initial_colors[3].word;
                effect_obj->update_callback = fade_timed_quad_vertices;
                register_node(effect_obj, draw_linked_records_zero_depth_bias);
                sprite = effect_obj->sprite;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                SET_BLIZZARD_STRIP(child_body, effect->points, 4);
                position = effect_obj->position;
                position->x.w.i = effect->origin_x;
                position->y.w.i = effect->origin_y;
                position->z.w.i = effect->origin_z;
                sprite = effect_obj->sprite;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                child_body->sprite_source = visible_quad_payload_template;
                sprite->source = &child_body->sprite_source;
            }
        }

        if (effect->countdown == 4) {
            for (step = 0; step < 6; step++) {
                s32 spawn_dx;
                s32 spawn_dy;
                s32 spawn_dz;
                spawn_dx = (s16)((effect->points[2].x +
                                  (effect->points[0].x - effect->points[2].x) * step / 6)
                                 << 1);
                spawn_dy = (s16)((effect->points[2].y +
                                  (effect->points[0].y - effect->points[2].y) * step / 6)
                                 << 1);
                spawn_dz = (s16)((effect->points[2].z +
                                  (effect->points[0].z - effect->points[2].z) * step / 6)
                                 << 1);
                create_fading_jittered_sprite(effect, effect_position, effect_sprite,
                                              spawn_dx, spawn_dy, spawn_dz);
            }
        }
        if (effect->countdown == 2) {
            for (step = 0; step < 12; step++) {
                s32 spawn_dx;
                s32 spawn_dy;
                s32 spawn_dz;
                spawn_dx = (s16)((effect->points[4].x +
                                  (effect->points[2].x - effect->points[4].x) * step / 12)
                                 << 1);
                spawn_dy = (s16)((effect->points[4].y +
                                  (effect->points[2].y - effect->points[4].y) * step / 12)
                                 << 1);
                spawn_dz = (s16)((effect->points[4].z +
                                  (effect->points[2].z - effect->points[4].z) * step / 12)
                                 << 1);
                create_fading_jittered_sprite(effect, effect_position, effect_sprite,
                                              spawn_dx, spawn_dy, spawn_dz);
            }
        }
        if (effect->countdown != 1) {
            return;
        }
        for (step = 0; step < 2; step++) {
            s32 spawn_dz;
            spawn_dz = (s16)((effect->points[6].z + (effect->points[4].z - effect->points[6].z) * step / 2) << 1);
            create_fading_jittered_sprite(
                effect, effect_position, effect_sprite,
                (effect->points[6].x + (effect->points[4].x - effect->points[6].x) * step / 2) << 1,
                ((effect->points[6].y + (effect->points[4].y - effect->points[6].y) * step / 2) << 1), spawn_dz);
        }
        return;

    case FADING_SEQUENCE_AT_TARGET: {
        s32 offset_z;
        ActorRecord *target;
        ObjectPosition *target_position;
        if (effect->countdown == 16) {
            target = primary_actor_record->creature.target;
            if (target != NULL) {
                target_position = NODE_HEADER(target)->position;
                for (offset_z = 0; -entity_height_offsets[target->creature.species] < offset_z; offset_z -= 15) {
                    create_origin_following_fade_sprite(effect, target_position, effect_sprite, 0, 0, offset_z);
                }
            }
        }
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            effect->countdown--;
            if (effect->countdown >= 0) {
                return;
            }
        }
        effect->spell.phase = FADING_SEQUENCE_WAIT_PARTS;
        return;
    }

    case FADING_SEQUENCE_WAIT_PARTS:
        if (fading_quad_effect_updated == 0) {
            g_dungeon_status.active_actor = NULL;
            reference_tile_object.depth_bias = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(effect);
            return;
        }
        fading_quad_effect_updated = 0;
    }
}
