#include "dungeon/effect/projected_quad_scratch.h"
/* Projected effect quads, linked trails, particle animation, and a timed attack sequence. */
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle/draw_linked_effect_chain.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"

/* Transforms four colored vertices and queues a visible shaded quad with the requested depth bias. */
void project_vertex_shaded_effect_quad(EntityEffectSequencePrefix *quad, ObjectPosition *position, SpriteFrameState *render_state, s16 depth_bias)
{
    GpuContext *render_context;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *mode;
    ProjectedShadedQuad *packet;
    const SpritePartTexture *texture;
    s32 ot_index;
    u16 render_flags;
    u8 texture_flags;
    GameWork *render_state_ptr = &g_game_work;
    MATRIX base_matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    render_state->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = render_state->angle_x;
    scratch->angles.vz = render_state->angle_z;
    scratch->angles.vy = render_state->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&base_matrix);
    CompMatrix(&base_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = render_state->source;
    scratch->render_flags = render_state->flags;

    mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = mode + 1;
    SetDrawMode(mode, 0, 1, GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0) & 0xFFFF, 0);
    addPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], mode);

    render_context = g_game_work.draw_buffer;
    packet = render_context->packetCursor;
    render_context->packetCursor = packet + 1;

    scratch->vertices[0].vx = quad->path[0];
    scratch->vertices[1].vx = quad->path[3];
    scratch->vertices[2].vx = quad->path[6];
    scratch->vertices[3].vx = quad->path[9];
    scratch->vertices[0].vy = quad->path[1];
    scratch->vertices[1].vy = quad->path[4];
    scratch->vertices[2].vy = quad->path[7];
    scratch->vertices[3].vy = quad->path[10];
    scratch->vertices[0].vz = quad->path[2];
    scratch->vertices[1].vz = quad->path[5];
    scratch->vertices[2].vz = quad->path[8];
    scratch->vertices[3].vz = quad->path[11];

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                             &scratch->vertices[2], &scratch->vertices[3],
                             &packet->xy0.word, &packet->xy1.word,
                             &packet->xy2.word, &packet->xy3.word,
                             &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
        if ((((u16)(packet->xy0.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy0.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy1.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy1.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy2.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy2.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy3.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy3.parts.y + 0x20) < 0x121))) {
            render_state->flags &= ~SPRITE_OFFSCREEN;
            texture_flags = texture->code;
            render_state->color.c.code = texture_flags;
            render_flags = scratch->render_flags;
            if (render_flags & SPRITE_SET_SEMI_TRANS) {
                render_state->color.c.code = (render_flags & SPRITE_SEMI_TRANS) ?
                    (texture_flags | GPU_CODE_SEMI_TRANS) : (texture_flags & ~GPU_CODE_SEMI_TRANS);
            }

            packet->color0.word = quad->colors[0].word;
            packet->color1.word = quad->colors[1].word;
            packet->color2.word = quad->colors[2].word;
            packet->color3.word = quad->colors[3].word;
            setlen(packet, GPU_POLY_G4_LENGTH);
            packet->color0.c.code = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode = render_state_ptr->draw_buffer->packetCursor;
            render_state_ptr->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, 1, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, 0);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }

    PopMatrix();
}

/* Draws a shaded quad for each node in the linked effect chain using that node's position and appearance. */
s32 draw_linked_effect_chain(EntityEffectSequencePrefix *quad, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;
    for (;;) {
        project_vertex_shaded_effect_quad(quad, position, sprite, 0);
        node = NODE_HEADER(quad)->chain_next;
        quad = NODE_BODY(node);
        if (node == 0) break;
        position = node->position;
        sprite = node->sprite;
    }
    return 0;
}

/* Changes paired byte fields at selected countdown stages and marks the effect for removal when the
   counter ends. */
void animate_paired_sprites_by_timer(EntityEffectSequenceBody *body)
{
    s16 timer;

    timer = body->prefix.timer3A;
    linked_effect_update_flag[0] = 1;
    switch (timer) {
    case 6:
    case 10:
        body->sprite_source[0].u0 -= 0x60;
        body->sprite_source[1].u0 -= 0x60;
        body->sprite_source[0].v0 += 0x20;
        body->sprite_source[1].v0 += 0x20;
        break;
    case 7:
    case 9:
    case 11:
    case 12:
        body->sprite_source[0].u0 += 0x20;
        body->sprite_source[1].u0 += 0x20;
        body->sprite_source[0].offset_x -= 1;
        body->sprite_source[1].offset_x += 1;
        break;
    case 5:
        body->sprite_source[0].height = 24;
        body->sprite_source[1].height = 24;
        body->sprite_source[0].offset_y = -12;
        body->sprite_source[1].offset_y = -12;
        body->sprite_source[0].u0 += 0x20;
        body->sprite_source[1].u0 += 0x20;
        break;
    case 3:
        body->sprite_source[0].height = 16;
        body->sprite_source[1].height = 16;
        body->sprite_source[0].offset_y = -8;
        body->sprite_source[1].offset_y = -8;
    /* fallthrough */
    case 4:
    case 8:
    case 13:
        body->sprite_source[0].u0 += 0x20;
        body->sprite_source[1].u0 += 0x20;
        break;
    }
    body->prefix.timer3A--;
    if (body->prefix.timer3A <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
/* Eight direction pairs for unit motion and eight spawn offsets of radius five. */
const SpriteDirectionSteps rotating_sprite_direction_steps = {{{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, 65535}, {0, 65535}, {1, 65535}}};
const SpriteDirectionSteps linked_effect_octant_offsets[1] = {{{{5, 0}, {5, 5}, {0, 5}, {-5, 5}, {-5, 0}, {-5, 65531}, {0, 65531}, {5, 65531}}}};

/* Moves and animates a sprite while fading its grayscale color in proportion to its remaining lifetime. */
void fade_moving_effect(RotatingDirectionalSpriteBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 brightness;
    s32 x;
    s32 y;
    s32 dx;
    s32 dy;
    u16 ticks_left;

    ticks_left = effect->ticks_left;
    linked_effect_update_flag[0] = 1;
    effect->ticks_left = ticks_left - 1;
    advance_sprite_animation_and_textures(sprite);
    brightness = (effect->ticks_left << 7) /
            effect->duration;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    x = motion->x.v;
    dx = motion->velocity_x.v;
    y = motion->y.v;
    dy = motion->velocity_y.v;
    motion->x.v = x + dx;
    motion->y.v = y + dy;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Fades the sprite's grayscale color in proportion to its remaining lifetime and removes it at zero. */
void fade_gray_sprite_by_remaining_life(GrayFadeEffectBody *fadeState, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    s32 brightness;
    u16 remainingTicks;

    remainingTicks = fadeState->ticks_left - 1;
    brightness = ((remainingTicks << 0x10) >> 9) /
                 fadeState->duration;
    linked_effect_update_flag[0] = 1;
    fadeState->ticks_left = remainingTicks;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    if ((s16)fadeState->ticks_left <= 0) {
        NODE_MARK_REMOVE(fadeState);
    }
}

/* Scales four saved vertex colors by the remaining lifetime and removes the effect when the countdown
   ends. */
void fade_quad_vertex_colors(EntityEffectSequencePrefix *fade)
{
    s32 color_index;
    s16 ticks_left;

    ticks_left = fade->timer3A;
    linked_effect_update_flag[0] = 1;
    ticks_left--;
    fade->timer3A = ticks_left;
    for (color_index = 0; color_index < 4; color_index++) {
        fade->colors[color_index].c.r =
            fade->initial_colors[color_index].c.r * fade->timer3A /
            fade->timer3C;
        fade->colors[color_index].c.g =
            fade->initial_colors[color_index].c.g * fade->timer3A /
            fade->timer3C;
        fade->colors[color_index].c.b =
            fade->initial_colors[color_index].c.b * fade->timer3A /
            fade->timer3C;
    }
    if (fade->timer3A <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}

/* Interpolates six saved geometry values and fades four vertex colors over the effect's countdown. */
void interpolate_quad_geometry_and_fade_colors(EntityEffectSequencePrefix *effect) {
    s32 blend_ticks;
    s32 elapsed_ticks;
    s32 color_index;
    s16 ticks_left;

    ticks_left = effect->timer3A - 1;
    linked_effect_update_flag[0] = 1;
    blend_ticks = effect->blend_ticks;
    effect->timer3A = ticks_left;
    elapsed_ticks = effect->timer3C - ticks_left;
    if (blend_ticks >= elapsed_ticks) {
        effect->path[0] = effect->path[6]
            + (effect->path[12] * elapsed_ticks / blend_ticks);
        effect->path[1] = effect->path[7]
            + (effect->path[13] * (effect->timer3C
            - effect->timer3A) / effect->blend_ticks);
        effect->path[2] = effect->path[8]
            + (effect->path[14] * (effect->timer3C
            - effect->timer3A) / effect->blend_ticks);
        effect->path[3] = effect->path[9]
            + (effect->path[15] * (effect->timer3C
            - effect->timer3A) / effect->blend_ticks);
        effect->path[4] = effect->path[10]
            + (effect->path[16] * (effect->timer3C
            - effect->timer3A) / effect->blend_ticks);
        effect->path[5] = effect->path[11]
            + (effect->path[17] * (effect->timer3C
            - effect->timer3A) / effect->blend_ticks);
    }
    for (color_index = 0; color_index < 4; color_index++) {
        effect->colors[color_index].c.r =
            effect->initial_colors[color_index].c.r * effect->timer3A / effect->timer3C;
        effect->colors[color_index].c.g =
            effect->initial_colors[color_index].c.g * effect->timer3A / effect->timer3C;
        effect->colors[color_index].c.b =
            effect->initial_colors[color_index].c.b * effect->timer3A / effect->timer3C;
    }
    if (effect->timer3A <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Fades and rotates a sprite while decrementing an extra byte field, then removes it when its
   countdown ends. */
void fade_and_rotate_effect_sprite(EntityEffectSequenceBody *effect, s32 unused, SpriteFrameState *sprite)
{
    s32 intensity;
    u16 ticks_left;

    ticks_left = effect->prefix.timer3A - 1;
    intensity = ((ticks_left << 16) >> 9) / effect->prefix.timer3C;
    linked_effect_update_flag[0] = 1;
    effect->prefix.timer3A = ticks_left;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    effect->sprite_source[0].offset_x -= 1;
    sprite->angle_z += effect->prefix.angle_step;
    if (effect->prefix.timer3A <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Rotates the sprite and fades its grayscale color in proportion to the countdown, then removes it. */
void rotate_and_fade_timed_sprite(EntityEffectSequencePrefix *work, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 scaled_count;
    u16 count;
    u16 angle;

    count = work->timer3A - 1;
    scaled_count = ((count << 16) >> 9) / work->timer3C;
    work->timer3A = count;
    angle = sprite->angle_z;
    linked_effect_update_flag[0] = 1;
    sprite->angle_z = angle + 0x190;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = scaled_count;
    if (work->timer3A > 0) {
        return;
    }
    NODE_MARK_REMOVE(work);
}

/* Offset the sprite from the saved origin and give it the selected direction step. */
void create_rotating_directional_sprite(LinkedTrailSpellBody *trail, ObjectPosition *unused_position,
                                        SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z)
{
    SpriteDirectionSteps direction_table;
    ObjectNodeHeader *node;
    SpriteFrameState *part;
    ObjectPosition *coords;
    RotatingDirectionalSpriteBody *setup;
    s16 direction;

    direction_table = rotating_sprite_direction_steps;
    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        setup = NODE_BODY(node);
        setup->ticks_left = 5;
        setup->duration = 5;
        node->update_callback = D_800246F0;
        register_node(node, project_sprite_chain);

        part = node->sprite;
        part->tpage_abr = BLEND_ADD;
        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        part->angle_z = (rand() & 7) << 9;
        part->depth_bias = 0;

        coords = node->position;
        coords->x.w.i = offset_x;
        coords->y.w.i = offset_y;
        coords->z.w.i = offset_z;
        coords->x.w.i += trail->base[0];
        coords->y.w.i += trail->base[1];
        coords->z.w.i += trail->base[2];

        direction = trail->direction;
        coords->velocity_x.v =
            direction_table.entries[direction].x << 20;
        direction = trail->direction;
        coords->velocity_y.v =
            direction_table.entries[direction].y << 20;

        part = node->sprite;
        part->scale_x = part->scale_y = ONE / 2;
        part->color.c.r = part->color.c.g = part->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(part, directional_sprite_entries, 0);
    }
}

/* spell.phase of the spell. */
enum LinkedTrailSpellPhase {
    LINKED_TRAIL_BEGIN = 0,
    LINKED_TRAIL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    LINKED_TRAIL_CAST = 2, /* create the parts of the effect in 33 ticks */
    LINKED_TRAIL_HOLD = 3, /* wait 17 ticks; with the player off screen go on at once */
    LINKED_TRAIL_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

/* Runs a timed attack visual sequence with particle bursts, linked trails, sound, and completion cleanup. */
void update_wind_cutter_spell(LinkedTrailSpellBody *entity, ObjectPosition *position, SpriteFrameState *saved_data) {
    SpriteDirectionSteps points;
    ObjectNodeHeader *task;
    EntityEffectSequenceBody *task_body;
    EntityEffectSequencePrefix *effect;
    SpriteFrameState *sprite;
    ObjectPosition *coord;
    ActorRecord *focus;
    ObjectPosition *focus_coord;
    s32 spawn_index;
    s32 path_pair;
    s32 sound_id;
    s32 saved_timer;
    s16 rechecked_timer;
    ActorRecord *start_world;

    points = *linked_effect_octant_offsets;

    entity->age++;

    switch (entity->spell.phase) {
    case LINKED_TRAIL_BEGIN:
        start_world = primary_actor_record;
        ((PlayerRecord *)start_world)->trail_sprite_source = 0;
        start_world->action_timer = 20;
        linked_effect_chain_count[0] = 6;
        entity->spell.phase++;
        entity->base[0] = view_reference_entity.x.w.i;
        entity->base[1] = view_reference_entity.y.w.i;
        linked_effect_target_sprite_commands.update_flag = 1;
        entity->base[2] = view_reference_entity.z.w.i;
    /* fallthrough */
    case LINKED_TRAIL_WAIT_RELEASE:
        if ((*entity->spell.context & ACTION_SPELL_RELEASED) != 0) {
            u16 angle;
            entity->timer = 33;
            primary_actor_record->action_data.halves.high--;
            primary_actor_record->tail.player.attack_spell_id = entity->spell.spell_id;
            angle = primary_actor_record->creature.facing;
            entity->spell.phase++;
            entity->age = 0;
            entity->direction = FACING_DIRECTION(angle);
            break;
        }
        break;

    case LINKED_TRAIL_CAST:
        entity->timer--;
        if (entity->timer <= 0) {
            entity->timer = 16;
            entity->spell.phase++;
            break;
        }

        if (entity->timer == 18) {
            spawn_index = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
            sound_id = AUDIO_RESUME_CD;
            if (spawn_index != SOUND_STATUS_PAUSED) {
                sound_id = AUDIO_PLAY_CD_CUE;
            }
            play_sound_if_enabled(sound_id);
        }

        if (entity->timer == 24) {
            if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, (SVECTOR *)&entity->x, 0) != 0) {
                for (spawn_index = 0; spawn_index < 10; spawn_index++) {
                    task = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                    task_body = NODE_BODY(task);
                    effect = &task_body->prefix;
                    if (task != 0) {
                        effect->timer3A = 20;
                        effect->timer3C = 20;
                        effect->angle_step = (rand() & 0xFF) + 200;
                        task->update_callback = fade_and_rotate_effect_sprite;
                        register_node(task, project_sprite_chain);
                        sprite = task->sprite;
                        sprite->tpage_abr = BLEND_ADD;
                        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        coord = task->position;
                        coord->x.w.i = entity->x + view_reference_entity.x.w.i;
                        coord->y.w.i = entity->y + view_reference_entity.y.w.i;
                        coord->z.w.i = entity->z + view_reference_entity.z.w.i;
                        sprite = task->sprite;
                        sprite->scale_x = sprite->scale_y = ONE;
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                        sprite->angle_x = (rand() & 0xF) << 8;
                        sprite->angle_y = (rand() & 0xF) << 8;
                        sprite->angle_z = (rand() & 0xF) << 8;
                        task_body->sprite_source[0] = *linked_effect_rotating_particle_command;
                        sprite->source = task_body->sprite_source;
                    }
                }
            }
        }

        if (entity->timer == 24) {
            if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, (SVECTOR *)&entity->x, 0) != 0) {
                task = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                task_body = NODE_BODY(task);
                effect = &task_body->prefix;
                if (task != 0) {
                    effect->timer3A = 20;
                    effect->timer3C = 20;
                    task->update_callback = rotate_and_fade_timed_sprite;
                    register_node(task, project_sprite_chain);
                    sprite = task->sprite;
                    sprite->tpage_abr = BLEND_ADD_QUARTER;
                    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    coord = task->position;
                    coord->x.w.i = entity->x + view_reference_entity.x.w.i;
                    coord->y.w.i = entity->y + view_reference_entity.y.w.i;
                    coord->z.w.i = entity->z + view_reference_entity.z.w.i;
                    sprite = task->sprite;
                    sprite->scale_x = sprite->scale_y = ONE;
                    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                    task_body->sprite_source[0] = linked_effect_sprite_command[0];
                    sprite->source = task_body->sprite_source;
                }
            }
        }

        if (entity->timer < 10) {
            if (entity->timer < 6) {
                if (entity->timer != 3) {
                    path_pair = 0;
                    if (entity->timer == 4) {
                        path_pair = 1;
                    }
                    if (entity->timer == 2) {
                        path_pair = 2;
                    }
                    if (entity->timer == 1) {
                        path_pair = 3;
                    }

                    if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, (SVECTOR *)&entity->x, 0) != 0) {
                        u32 dim_color;
                        entity->path[path_pair * 2][0] = entity->x / 2 + (view_reference_entity.x.w.i - entity->base[0]) / 2;
                        entity->path[path_pair * 2][1] = entity->y / 2 + (view_reference_entity.y.w.i - entity->base[1]) / 2;
                        entity->path[path_pair * 2][2] = entity->z / 2 + (view_reference_entity.z.w.i - entity->base[2]) / 2;
                        entity->path[path_pair * 2 + 1][0] = entity->x / 4 + (view_reference_entity.x.w.i - entity->base[0]) / 2;
                        entity->path[path_pair * 2 + 1][1] = entity->y / 4 + (view_reference_entity.y.w.i - entity->base[1]) / 2;
                        entity->path[path_pair * 2 + 1][2] = entity->z / 4 + (view_reference_entity.z.w.i - entity->base[2]) / 2;

                        if (entity->timer == 4) {
                            task = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                            task_body = NODE_BODY(task);
                            effect = &task_body->prefix;
                            if (task != 0) {
                                effect->timer3A = 20;
                                effect->timer3C = 20;
                                task->update_callback = fade_quad_vertex_colors;
                                register_node(task, draw_linked_effect_chain);
                                sprite = task->sprite;
                                sprite->tpage_abr = BLEND_ADD;
                                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                                effect->path[0] = entity->path[2][0];
                                effect->path[1] = entity->path[2][1];
                                effect->path[2] = entity->path[2][2];
                                effect->path[3] = entity->path[0][0];
                                effect->path[4] = entity->path[0][1];
                                effect->path[5] = entity->path[0][2];
                                effect->path[6] = entity->path[3][0];
                                effect->path[7] = entity->path[3][1];
                                effect->path[8] = entity->path[3][2];
                                effect->path[9] = entity->path[1][0];
                                effect->path[10] = entity->path[1][1];
                                effect->path[11] = entity->path[1][2];
                                coord = task->position;
                                coord->x.w.i = entity->base[0];
                                coord->y.w.i = entity->base[1];
                                coord->z.w.i = entity->base[2];
                                sprite = task->sprite;
                                sprite->scale_x = sprite->scale_y = ONE;
                                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                                task_body->sprite_source[0] = linked_effect_sprite_command[0];
                                sprite->source = task_body->sprite_source;
                            }
                        }

                        if (entity->timer == 2) {
                            task = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                            task_body = NODE_BODY(task);
                            effect = &task_body->prefix;
                            if (task != 0) {
                                s32 bright_color;
                                bright_color = 0x804020;
                                dim_color = 0x201008;
                                effect->initial_colors[0].word = bright_color;
                                effect->initial_colors[2].word = dim_color;
                                effect->initial_colors[3].word = dim_color;
                                effect->initial_colors[1].word = bright_color;
                                effect->colors[0].word = effect->initial_colors[0].word;
                                effect->colors[1].word = effect->initial_colors[1].word;
                                effect->colors[2].word = effect->initial_colors[2].word;
                                effect->colors[3].word = effect->initial_colors[3].word;
                                effect->timer3A = 20;
                                effect->timer3C = 20;
                                task->update_callback = fade_quad_vertex_colors;
                                register_node(task, draw_linked_effect_chain);
                                sprite = task->sprite;
                                sprite->tpage_abr = BLEND_ADD;
                                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                                effect->path[0] = entity->path[4][0];
                                effect->path[1] = entity->path[4][1];
                                effect->path[2] = entity->path[4][2];
                                effect->path[3] = entity->path[2][0];
                                effect->path[4] = entity->path[2][1];
                                effect->path[5] = entity->path[2][2];
                                effect->path[6] = entity->path[5][0];
                                effect->path[7] = entity->path[5][1];
                                effect->path[8] = entity->path[5][2];
                                effect->path[9] = entity->path[3][0];
                                effect->path[10] = entity->path[3][1];
                                effect->path[11] = entity->path[3][2];
                                coord = task->position;
                                coord->x.w.i = entity->base[0];
                                coord->y.w.i = entity->base[1];
                                coord->z.w.i = entity->base[2];
                                sprite = task->sprite;
                                sprite->scale_x = sprite->scale_y = ONE;
                                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                                task_body->sprite_source[0] = linked_effect_sprite_command[0];
                                sprite->source = task_body->sprite_source;
                            }
                        }

                        saved_timer = entity->timer;
                        if (saved_timer == 1) {
                            task = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                            task_body = NODE_BODY(task);
                            effect = &task_body->prefix;
                            if (task != 0) {
                                s32 bright_color;
                                bright_color = 0x804020;
                                dim_color = 0x201008;
                                effect->initial_colors[0].word = bright_color;
                                effect->initial_colors[2].word = dim_color;
                                effect->initial_colors[3].word = dim_color;
                                effect->initial_colors[1].word = bright_color;
                                effect->colors[0].word = effect->initial_colors[0].word;
                                effect->colors[1].word = effect->initial_colors[1].word;
                                effect->colors[2].word = effect->initial_colors[2].word;
                                effect->colors[3].word = effect->initial_colors[3].word;
                                effect->timer3A = 20;
                                effect->timer3C = 20;
                                task->update_callback = fade_quad_vertex_colors;
                                register_node(task, draw_linked_effect_chain);
                                sprite = task->sprite;
                                sprite->tpage_abr = BLEND_ADD;
                                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                                effect->path[0] = entity->path[6][0];
                                effect->path[1] = entity->path[6][1];
                                effect->path[2] = entity->path[6][2];
                                effect->path[3] = entity->path[4][0];
                                effect->path[4] = entity->path[4][1];
                                effect->path[5] = entity->path[4][2];
                                effect->path[6] = entity->path[7][0];
                                effect->path[7] = entity->path[7][1];
                                effect->path[8] = entity->path[7][2];
                                effect->path[9] = entity->path[5][0];
                                effect->path[10] = entity->path[5][1];
                                effect->path[11] = entity->path[5][2];
                                coord = task->position;
                                coord->x.w.i = entity->base[0];
                                coord->y.w.i = entity->base[1];
                                coord->z.w.i = entity->base[2];
                                sprite = task->sprite;
                                sprite->scale_x = sprite->scale_y = ONE;
                                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                                task_body->sprite_source[0] = linked_effect_sprite_command[0];
                                sprite->source = task_body->sprite_source;
                            }

                            rechecked_timer = entity->timer;
                            if (rechecked_timer == saved_timer) {
                                task = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                                task_body = NODE_BODY(task);
                                effect = &task_body->prefix;
                                if (task != 0) {
                                    effect->timer3A = 20;
                                    effect->timer3C = 20;
                                    effect->initial_colors[0].word = 0x10000;
                                    effect->initial_colors[2].word = 0x804020;
                                    effect->initial_colors[3].word = 0x804020;
                                    effect->initial_colors[1].word = 0x10000;
                                    effect->blend_ticks = 2;
                                    effect->colors[0].word = effect->initial_colors[0].word;
                                    effect->colors[1].word = effect->initial_colors[1].word;
                                    effect->colors[2].word = effect->initial_colors[2].word;
                                    effect->colors[3].word = effect->initial_colors[3].word;
                                    task->update_callback = interpolate_quad_geometry_and_fade_colors;
                                    register_node(task, draw_linked_effect_chain);
                                    sprite = task->sprite;
                                    sprite->tpage_abr = BLEND_ADD;
                                    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                                    effect->path[0] = entity->path[4][0];
                                    effect->path[1] = entity->path[4][1];
                                    effect->path[2] = entity->path[4][2];
                                    effect->path[3] = entity->path[2][0];
                                    effect->path[4] = entity->path[2][1];
                                    effect->path[5] = entity->path[2][2];
                                    effect->path[6] = entity->path[4][0];
                                    effect->path[7] = entity->path[4][1];
                                    effect->path[8] = entity->path[4][2];
                                    effect->path[9] = entity->path[2][0];
                                    effect->path[10] = entity->path[2][1];
                                    effect->path[11] = entity->path[2][2];
                                    effect->path[12] = points.entries[entity->direction].x * 8;
                                    effect->path[13] = points.entries[entity->direction].y * 8;
                                    effect->path[14] = 0;
                                    effect->path[15] = points.entries[entity->direction].x * 8;
                                    effect->path[16] = points.entries[entity->direction].y * 8;
                                    effect->path[17] = 0;
                                    coord = task->position;
                                    coord->x.w.i = entity->base[0];
                                    coord->y.w.i = entity->base[1];
                                    coord->z.w.i = entity->base[2];
                                    sprite = task->sprite;
                                    sprite->scale_x = sprite->scale_y = ONE;
                                    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                                        COLOR_NEUTRAL_LEVEL;
                                    task_body->sprite_source[0] = linked_effect_sprite_command[0];
                                    sprite->source = task_body->sprite_source;
                                }

                                saved_timer = entity->timer;
                                if (saved_timer == rechecked_timer) {
                                    task = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                                    task_body = NODE_BODY(task);
                                    effect = &task_body->prefix;
                                    if (task != 0) {
                                        effect->timer3A = 20;
                                        effect->timer3C = 20;
                                        effect->initial_colors[0].word = 0x10000;
                                        effect->initial_colors[2].word = 0x804020;
                                        effect->initial_colors[3].word = 0x804020;
                                        effect->initial_colors[1].word = 0x10000;
                                        effect->blend_ticks = 2;
                                        effect->colors[0].word = effect->initial_colors[0].word;
                                        effect->colors[1].word = effect->initial_colors[1].word;
                                        effect->colors[2].word = effect->initial_colors[2].word;
                                        effect->colors[3].word = effect->initial_colors[3].word;
                                        task->update_callback = interpolate_quad_geometry_and_fade_colors;
                                        register_node(task, draw_linked_effect_chain);
                                        sprite = task->sprite;
                                        sprite->tpage_abr = BLEND_ADD;
                                        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                                        effect->path[0] = entity->path[6][0];
                                        effect->path[1] = entity->path[6][1];
                                        effect->path[2] = entity->path[6][2];
                                        effect->path[3] = entity->path[4][0];
                                        effect->path[4] = entity->path[4][1];
                                        effect->path[5] = entity->path[4][2];
                                        effect->path[6] = entity->path[6][0];
                                        effect->path[7] = entity->path[6][1];
                                        effect->path[8] = entity->path[6][2];
                                        effect->path[9] = entity->path[4][0];
                                        effect->path[10] = entity->path[4][1];
                                        effect->path[11] = entity->path[4][2];
                                        effect->path[12] = points.entries[entity->direction].x * 8;
                                        effect->path[13] = points.entries[entity->direction].y * 8;
                                        effect->path[14] = 0;
                                        effect->path[15] = points.entries[entity->direction].x * 8;
                                        effect->path[16] = points.entries[entity->direction].y * 8;
                                        effect->path[17] = 0;
                                        coord = task->position;
                                        coord->x.w.i = entity->base[0];
                                        coord->y.w.i = entity->base[1];
                                        coord->z.w.i = entity->base[2];
                                        sprite = task->sprite;
                                        sprite->scale_x = sprite->scale_y = ONE;
                                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                                            COLOR_NEUTRAL_LEVEL;
                                        task_body->sprite_source[0] = linked_effect_sprite_command[0];
                                        sprite->source = task_body->sprite_source;
                                    }

                                    if (entity->timer == saved_timer) {
                                        s32 fraction;
                                        s32 trail_x;
                                        s32 trail_y;
                                        s32 trail_z;

                                        for (saved_timer = 0; saved_timer < 16; saved_timer++) {
                                            fraction = saved_timer << 1;
                                            trail_x = entity->path[6][0] * 2 + (entity->path[2][0] - entity->path[6][0]) * fraction / 16;
                                            trail_y = entity->path[6][1] * 2 + (entity->path[2][1] - entity->path[6][1]) * fraction / 16;
                                            trail_z = entity->path[6][2] * 2 + (entity->path[2][2] - entity->path[6][2]) * fraction / 16;
                                            create_rotating_directional_sprite(entity, position, saved_data, trail_x, trail_y, trail_z);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        focus = primary_actor_record->creature.target;
        if (focus != 0 && entity->timer == 1) {
            task = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            task_body = NODE_BODY(task);
            effect = &task_body->prefix;
            if (task != 0) {
                effect->timer3A = 13;
                effect->timer3C = 13;
                task->update_callback = animate_paired_sprites_by_timer;
                register_node(task, project_sprite_chain);
                sprite = task->sprite;
                sprite->depth_bias = 6;
                sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
                focus_coord = NODE_HEADER(focus)->position;
                coord = task->position;
                coord->x.w.i = focus_coord->x.w.i;
                coord->y.w.i = focus_coord->y.w.i;
                coord->z.w.i = focus_coord->z.w.i - (entity_height_offsets[focus->creature.species] >> 1);
                sprite = task->sprite;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                task_body->sprite_source[0] = linked_effect_target_sprite_commands.parts[0];
                task_body->sprite_source[1] = linked_effect_target_sprite_commands.parts[1];
                sprite->source = task_body->sprite_source;
                break;
            }
        }
        break;

    case LINKED_TRAIL_HOLD:
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) != 0 || --entity->timer < 0) {
            entity->spell.phase = LINKED_TRAIL_WAIT_PARTS;
        }
        /* fallthrough */

    case LINKED_TRAIL_WAIT_PARTS:
        if (linked_effect_update_flag[0] == 0) {
            g_dungeon_status.active_actor = 0;
            linked_effect_chain_count[0] = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(entity);
            break;
        }
        linked_effect_update_flag[0] = 0;
        break;

    default:
        break;
    }
}
