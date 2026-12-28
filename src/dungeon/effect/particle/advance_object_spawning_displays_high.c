#include "shared/sprite_part_command.h"
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "shared/audio_commands.h"
/* Particle rendering, timed display slots, and an actor tint and particle sequence. */
#include "dungeon/effect/particle/advance_object_spawning_displays_high.h"
#include "dungeon/effect/sprite/timed_projectile_entries.h"
#include "dungeon/effect/sprite/high_particle_entries.h"
#include "shared/dungeon_sprite_data.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/particle.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "shared/actor_status_flags.h"
#include "dungeon/system.h"
#include "dungeon/effect/screen.h"

TintParticleSequenceCallback const dungeon_1960800_entry = update_flay_finger_spell;
const RectTable high_particle_texture_rects = {{{832,320,64,64},{832,384,64,64},{832,448,64,64},{896,256,64,64},{896,320,64,64},{896,384,64,64},{896,448,64,64},{832,256,64,64}}};

/* Advance the effect fade and mark it finished when its countdown expires. */

/* Fades a red-tinted sprite, adjusts its offset, and clears the owner's indexed slot when the
   countdown ends. */
void fade_tinted_display_sprite(FreeSlotDisplayEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 shade;
    u16 frames_left;

    frames_left = effect->remaining - 1;
    shade = ((frames_left << 0x10) >> 9) / effect->fade_duration;
    tint_particle_effect_updated = 1;
    effect->remaining = frames_left;
    sprite->color.c.g = sprite->color.c.b = shade;
    sprite->color.c.r = shade + 0x10;
    if (sprite->depth_bias >= -6) {
        sprite->depth_bias -= 2;
    }
    if ((s16)effect->remaining <= 0) {
        effect->owner->slot_flags[effect->slot_index] = 0;
        NODE_MARK_REMOVE(effect);
    }
}

/* Draws the player into a free texture slot and leaves it as a red copy that fades; removes the owner when its timer ends. */
void spawn_red_player_afterimage(DisplaySpawnerEffectBody *owner) {
    s16 center[2];
    RectTable rect_table = high_particle_texture_rects;
    s16 slot;
    ObjectNodeHeader *effect;
    FreeSlotDisplayEffectBody *effect_work;
    SpriteFrameState *display;
    ObjectPosition *vector_src;
    ObjectPosition *vector_dst;


    for (slot = 0; slot < 8; slot++) {
        if (owner->slot_flags[slot] == 0) {
            break;
        }
    }

    if (slot != 8) {
        owner->slot_flags[slot] = 1;
        center[0] = rect_table.rect[slot].x + (rect_table.rect[slot].w >> 1);
        center[1] = rect_table.rect[slot].y + 0x30;
        draw_transformed_sprite_with_clip_rect(primary_actor_record, &rect_table.rect[slot], center, 1, 1);

        effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != 0) {
            effect_work = NODE_BODY(effect);
            effect_work->remaining = 7;
            effect_work->fade_duration = 7;
            effect_work->slot_index = slot;
            effect_work->owner = owner;
            effect->update_callback = fade_tinted_display_sprite;
            register_node(effect, project_sprite_chain);

            display = effect->sprite;
            display->depth_bias = 4;
            display->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

            vector_src = NODE_HEADER(primary_actor_record)->position;
            vector_dst = effect->position;
            vector_dst->x.v = vector_src->x.v;
            vector_dst->y.v = vector_src->y.v;
            vector_dst->z.v = vector_src->z.v;

            display = effect->sprite;
            display->scale_x = display->scale_y = ONE;
            display->color.c.r = display->color.c.g = display->color.c.b = COLOR_NEUTRAL_LEVEL;

            effect_work->part = tint_particle_sprite_data;
            display->source = &effect_work->part;
            effect_work->part.u0 = rect_table.rect[slot].x - 0x40;
            effect_work->part.v0 = rect_table.rect[slot].y;
        }
    }

    if (--owner->timer <= 0) {
        NODE_MARK_REMOVE(owner);
    }
}



/* Creates an object linked to the source with its position and default part data. */
void create_red_player_afterimage_spawner(SpellEffectHeader *owner, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    ObjectPosition *position;
    SpriteFrameState *part;
    ObjectNodeHeader *object;
    DisplaySpawnerEffectBody *state;
    ObjectPosition *source_position;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        state = NODE_BODY(object);
        state->timer = 0xB;
        state->source_owner = owner;
        object->update_callback = &spawn_red_player_afterimage;
        register_node(object, project_sprite_chain);
        part = object->sprite;
        part->tpage_abr = BLEND_ADD;
        part->depth_bias = 0;
        part->flags = part->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        source_position = NODE_HEADER(owner)->position;
        position = object->position;
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        position->z.v = source_position->z.v;
        part = object->sprite;
        part->scale_y = 0;
        part->scale_x = 0;
        part->color.c.b = 0;
        part->color.c.g = 0;
        part->color.c.r = 0;
        state->part = tint_particle_sprite_data;
        part->source = &state->part;
    }
}

/*
 * Projects linked points and queues shaded tiles with draw-mode packets.
 *
 * Shaded tile primitive (code 0x6A, 3 words).
 */
s32 draw_brightness_scaled_point_chain(PointRecord *first_point, ObjectPosition *first_position, SpriteFrameState *unused_sprite)
{
    PointRecord *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    GpuContext *render_ctx = render_state->draw_buffer;
    void *packet_start;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *tile;
    DR_MODE *draw_mode;
    s32 color_value;
    s32 draw_page;
    ObjectNodeHeader *next_node;

    packet_start = render_ctx->packetCursor;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    for (;;) {
        tile = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = tile + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &tile->xy,
                                       &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            tile->color.word = point->color;

            tile->color.c.r = tile->color.c.r * point->brightness / 128;

            tile->color.c.g = tile->color.c.g * point->brightness / 128;

            color_value = tile->color.c.b * point->brightness;
            tile->color.c.b = (color_value / 128);

            setlen(tile, GPU_TILE_1_LENGTH);
            tile->color.c.code = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, 0, draw_page, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        /* the preceding header's +0x18 holds the next node */
        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != 0) {
            point = NODE_BODY(next_node);
            position = next_node->position;
            continue;
        }

        break;
    }

    render_state->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Let the point rise, dim it and remove it when its brightness runs out. */
void raise_and_fade_point(PointRecord *point, ObjectPosition *position)
{
    position->z.v -= WORLD_UNITS(3) / 2;
    tint_particle_effect_updated = 1;
    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Spawn and initialize an object at a randomized offset from its parent. */
void spawn_rising_point_near_parent(ObjectNodeHeader *parent_node, s32 direction, s32 color, s32 brightness,
                   s16 x_offset, s16 y_offset, s16 z_offset) {
    ObjectNodeHeader *spawned;
    PointRecord *state;
    s32 jitter;

    spawned = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent_node->next);
    if (spawned != 0) {
        spawned->update_callback = raise_and_fade_point;
        jitter = rand();
        spawned->position->x.w.i =
            (u16)(parent_node->position->x.w.i +
            (jitter & 0xF) + (x_offset - 8));
        jitter = rand();
        spawned->position->y.w.i =
            (u16)(parent_node->position->y.w.i +
            (jitter & 0xF) + (y_offset - 8));
        state = NODE_BODY(spawned);
        jitter = rand();
        spawned->position->z.w.i =
            (u16)(parent_node->position->z.w.i +
            (jitter & 0x1F) + (z_offset - 0x10));
        state->direction = direction;
        state->brightness = brightness;
        register_node(spawned, draw_brightness_scaled_point_chain);
        state->color = color;
    }
}

/* Advance animation values and set completion flags when the countdown expires. */
void expand_rotating_countdown_sprite(RotatingCountdownSpriteBody *countdown_state, ObjectPosition *unused_position, SpriteFrameState *animation_state)
{
    s32 remaining_ticks;

    countdown_state->ticks_remaining--;
    animation_state->scale_x += 0x320;
    animation_state->scale_y += 0x320;
    animation_state->angle_z += 0x190;
    remaining_ticks = countdown_state->ticks_remaining;
    tint_particle_effect_updated = 1;
    if (remaining_ticks <= 0) {
        NODE_MARK_REMOVE(countdown_state);
    }
}

// Decrement the object's timer, call its handler, and set expiry flags when the timer runs out.
void advance_timed_effect_animation(TintAnimationBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    tint_particle_effect_updated = 1;
    body->timer--;
    advance_sprite_animation_and_textures(sprite);
    if (body->timer <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Decrements the object counter and sets flags when it reaches zero. */
void tick_packed_sprite_countdown(PackedSpriteEffectBody *body)
{
    tint_particle_effect_updated = 1;
    body->remaining--;
    if (body->remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}


/* Create an object with copied position and packed data, and initialize its rendering state. */
PackedSpriteEffectBody *create_packed_sprite_effect(SpellEffectHeader *source, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, const SpritePartTexture *packed_data, s32 render_param, s32 render_x,
    s32 render_y, s32 render_mode) {
    s16 render_param_copy;
    ObjectPosition *position;
    SpriteFrameState *render_state;
    PackedSpriteEffectBody *state;
    ObjectNodeHeader *object;
    ObjectPosition *source_position;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        state = NODE_BODY(object);
        state->remaining = 0x3C;
        object->update_callback = &tick_packed_sprite_countdown;
        register_node(object, project_sprite_chain);
        render_state = object->sprite;
        render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_param_copy = render_param;
        render_state->tpage_abr = render_param_copy << 5;
        render_state->flags |= SPRITE_HIDDEN;
        source_position = NODE_HEADER(source)->position;
        position = object->position;
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        position->z.v = source_position->z.v;
        render_state = object->sprite;
        render_state->scale_x = render_x;
        render_state->scale_y = render_y;
        render_state->color.c.g = render_state->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_state->color.c.r = render_mode;
        state->part = *packed_data;
        render_state->source = &state->part;
        return state;
    } else {
        return NULL;
    }
}

/* Masks the random value to seven bits and forces bits 0x60 in the result. */
static __inline__ u8 particle_alpha_from_random(s32 random_bits)
{
    return (random_bits & 0x7F) | 0x60;
}

/* spell.phase of the spell. */
enum TintParticlesPhase {
    TINT_PARTICLES_BEGIN = 0, /* create the two images */
    TINT_PARTICLES_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the object that shows the images */
    TINT_PARTICLES_CHARGE = 2, /* wait 20 ticks; in the last ten let points rise from the player */
    TINT_PARTICLES_TINT_TARGET = 3, /* tint the target for 17 ticks, throw particles from the player in the first four; no damage; with the player off screen go on at once */
    TINT_PARTICLES_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

/* Updates a dungeon effect, spawning particles and fading the actor model through its states. */
void update_flay_finger_spell(TintParticleSequence *effect, ObjectPosition *effect_pos, SpriteFrameState *effect_data)
{
    ObjectPosition *position = effect_pos;
    SpriteFrameState *effect_context = effect_data;
    TintAnimationBody *burst_tail;
    RotatingCountdownSpriteBody *countdown;
    u32 sprite_rgb;
    s32 particle_value;
    SpriteFrameState *model_color;
    ActorRecord *target_actor;
    SpriteFrameState *sprite;
    ObjectNodeHeader *particle;
    ObjectPosition *world_offset;
    ActorRecord *actor;
    ObjectPosition *actor_pos;
    void *actor_position;
    SpriteFrameState *dungeon_2;
    s32 fade;
    void (*spawn_data)(TintAnimationBody *, ObjectPosition *, SpriteFrameState *);
    void (*particle_script)(TintAnimationBody *, ObjectPosition *, SpriteFrameState *);
    SpriteFrameState *spawn_tile;
    s32 particle_index;
    s32 initial_color;
    SpellEffectHeader *init_object;
    s32 state;
    s32 particle_level;
    s16 texture_rect[6];
    s32 component;
    u32 bits;
    u32 mode_a = 0;
    u32 mode_b = 0;
    u32 mode_c = 0;

    effect->tick++;
    state = effect->spell.phase;
    effect_context = effect_data;
    switch (state) {
    case TINT_PARTICLES_BEGIN:
        initial_color = COLOR_NEUTRAL;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
        reference_tile_object.depth_bias = 6;
        effect->clearing_display = create_packed_sprite_effect(&effect->spell, position, effect_context, tint_particle_display_a_source,
                                                     1, 0x1000, 0x1000, initial_color);
        effect->overlay_display = create_packed_sprite_effect(&effect->spell, position, effect_context, tint_particle_display_b_source,
                                                     2, 0xE00, 0xE00, 0x00E0E0E0);
        tint_particle_effect_updated = 1; effect->spell.phase++;

    /* fallthrough */
    case TINT_PARTICLES_WAIT_RELEASE:
        if ((*effect->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        init_object = &effect->spell;
        actor = primary_actor_record;
        effect->timer = 0x14;
        actor->action_data.halves.high--;
        actor->tail.player.attack_spell_id = effect->spell.spell_id;
        component = (u16)primary_actor_record->creature.facing;
        effect->spell.phase++;
        effect->facing = component;
        create_red_player_afterimage_spawner(init_object, position, effect_context);
        if (effect->overlay_display != 0) {
            texture_rect[0] = 0x340;
            texture_rect[1] = 0x100;
            texture_rect[2] = 0x40;
            texture_rect[3] = 0x40;
            texture_rect[4] = 0x360;
            texture_rect[5] = 0x120;
            draw_transformed_sprite_with_clip_rect(effect->overlay_display, texture_rect, &texture_rect[4], 0, 1);
        }
        if (effect->clearing_display == 0) {
            return;
        }
        texture_rect[0] = 0x340;
        texture_rect[1] = 0x100;
        texture_rect[2] = 0x40;
        texture_rect[3] = 0x40;
        texture_rect[4] = 0x360;
        texture_rect[5] = 0x120;
        draw_transformed_sprite_with_clip_rect(effect->clearing_display, texture_rect, &texture_rect[4], 1, 1);
        return;

    case TINT_PARTICLES_CHARGE:
        effect->timer--;
        if (effect->timer <= 0) {
            effect->timer = 0x10;
            effect->spell.phase++;
        }
        if (effect->timer == 0x13) {
            if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            } else {
                play_sound_if_enabled(AUDIO_RESUME_CD);
            }
        }
        if (effect->timer < 11) {
            SpriteFrameState *reference_sprite = &reference_tile_object;
            if (get_sprite_attachment_vector(reference_sprite->source, reference_sprite,
                              (SVECTOR *)&effect->attachment_x, 0) != 0) {
                for (particle_index = 0; particle_index < 4; particle_index++) {
                    sprite_rgb = rand();
                    sprite_rgb = particle_alpha_from_random(sprite_rgb);
                    particle_level = effect->facing;
                    particle_value = effect->attachment_x;
                    spawn_rising_point_near_parent(NODE_HEADER(primary_actor_record),
                                  particle_level, 0x002020F0,
                                  sprite_rgb,
                                  particle_value, effect->attachment_y,
                                  effect->attachment_z);
                }
                particle_index = 0;
                spawn_data = advance_timed_effect_animation;
                world_offset = &view_reference_entity;
                sprite_rgb = COLOR_NEUTRAL_LEVEL;
                do {
                    particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                    if (particle != 0) {
                        burst_tail = NODE_BODY(particle);
                        burst_tail->timer = 8;
                        particle->update_callback = spawn_data;
                        register_node(particle, project_sprite_chain);
                        sprite = particle->sprite;
                        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                        position = particle->position;
                        if ((rand() & 1) == 0) {
                            sprite->flags |= SPRITE_FLIP_X;
                        }
                        position->x.w.i = effect->attachment_x;
                        position->y.w.i = effect->attachment_y;
                        position->z.w.i = effect->attachment_z;
                        position->x.w.i += world_offset->x.w.i;
                        position->y.w.i += world_offset->y.w.i;
                        position->z.w.i += world_offset->z.w.i;
                        if (particle_index != 0) {
                            bits = rand() & 0x1F;
                            component = ((u16)(position->x.w.i));
                            component -= 0x10;
                            component += bits;
                            position->x.w.i = component;
                            bits = rand() & 0x1F;
                            component = ((u16)(position->y.w.i));
                            component -= 0x10;
                            component += bits;
                            position->y.w.i = component;
                            bits = rand() & 0x1F;
                            component = ((u16)(position->z.w.i));
                            component -= 0x10;
                            component += bits;
                            position->z.w.i = component;
                        }
                        sprite = particle->sprite;
                        if (particle_index != 0) {
                            void *animation = &timed_projectile_sprite_entries;
                            s16 anim_context = 0;
                            mode_c = BLEND_ADD;
                            sprite->tpage_abr = mode_c;
                            sprite->scale_x = sprite->scale_y = ONE;
                            select_record_entry_and_value(sprite, animation, anim_context);
                        } else {
                            void *animation = high_particle_sprite_entries;
                            s16 anim_context = 0;
                            sprite->scale_x = sprite->scale_y = ONE * 2;
                            sprite->tpage_abr = BLEND_ADD;
                            select_record_entry_and_value(sprite, animation, anim_context);
                        }
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = sprite_rgb;
                    }
                    particle_index++;
                } while (particle_index < 4);
                if (effect->timer < 6) {
                    effect->midpoint_x =
                        ((s16)effect->attachment_x + effect->previous_x) / 2;
                    effect->midpoint_y =
                        ((s16)effect->attachment_y + effect->previous_y) / 2;
                    effect->midpoint_z =
                        ((s16)effect->attachment_z + effect->previous_z) / 2;
                    for (particle_index = 0; particle_index < 4; particle_index++) {
                        sprite_rgb = rand();
                        sprite_rgb = particle_alpha_from_random(sprite_rgb);
                        particle_level = effect->facing;
                        particle_value = effect->midpoint_x;
                        spawn_rising_point_near_parent(NODE_HEADER(primary_actor_record),
                                      particle_level, 0x002020F0,
                                      sprite_rgb,
                                      particle_value, effect->midpoint_y,
                                      effect->midpoint_z);
                    }
                    particle_index = 0;
                    spawn_data = advance_timed_effect_animation;
                    world_offset = &view_reference_entity;
                    sprite_rgb = COLOR_NEUTRAL_LEVEL;
                    do
                    {
                        particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                        if (particle != 0) {
                            burst_tail = NODE_BODY(particle);
                            burst_tail->timer = 8;
                            particle->update_callback = spawn_data;
                            register_node(particle, project_sprite_chain);
                            sprite = particle->sprite;
                            sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                            position = particle->position;
                            if ((rand() & 1) == 0) {
                                sprite->flags |= SPRITE_FLIP_X;
                            }
                            position->x.w.i = effect->midpoint_x;
                            position->y.w.i = effect->midpoint_y;
                            position->z.w.i = effect->midpoint_z;
                            position->x.w.i += world_offset->x.w.i;
                            position->y.w.i += world_offset->y.w.i;
                            position->z.w.i += world_offset->z.w.i;
                            if (particle_index != 0) {
                                bits = rand() & 0xF;
                                component = ((u16)(position->x.w.i));
                                component -= 8;
                                component += bits;
                                position->x.w.i = component;
                                bits = rand() & 0xF;
                                component = ((u16)(position->y.w.i));
                                component -= 8;
                                component += bits;
                                position->y.w.i = component;
                                bits = rand() & 0x1F;
                                component = ((u16)(position->z.w.i));
                                component -= 0x10;
                                component += bits;
                                position->z.w.i = component;
                                sprite = particle->sprite;
                            } else {
                                sprite = particle->sprite;
                            }
                            if (particle_index != 0) {
                                void *animation = &timed_projectile_sprite_entries;
                                s16 anim_context = 0;
                                mode_a = BLEND_ADD;
                                sprite->tpage_abr = mode_a;
                                sprite->scale_x = sprite->scale_y = ONE;
                                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                                    sprite_rgb;
                                select_record_entry_and_value(sprite, animation, anim_context);
                            } else {
                                void *animation = high_particle_sprite_entries;
                                s16 anim_context = 0;
                                sprite->scale_x = sprite->scale_y = ONE * 2;
                                mode_b = BLEND_ADD;
                                sprite->tpage_abr = mode_b;
                                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                                    sprite_rgb;
                                select_record_entry_and_value(sprite, animation, anim_context);
                            }
                        }
                        particle_index++;
                    }
                    while (particle_index < 4);
                }
                bits = effect->attachment_x;
                component = effect->attachment_y;
                particle_value = effect->attachment_z;
                effect->previous_x = bits;
                effect->previous_y = component;
                effect->previous_z = particle_value;
            }
        }

        if (effect->timer != 11) {
            return;
        }
        particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (particle == 0) {
            return;
        }
        countdown = NODE_BODY(particle);
        countdown->ticks_remaining = 6;
        particle->update_callback = &expand_rotating_countdown_sprite;
        register_node(particle, project_sprite_chain);
        bits = 0x20;
        sprite = particle->sprite;
        /* BYTES: the halfword is stored through a cast; a plain member store moves relative to the primary_actor_record read. */
        *(u16 *)&sprite->tpage_abr = bits;
        {
            s16 *depth_bias = &sprite->depth_bias;

            *depth_bias = 8;
        }
        actor_position = primary_actor_record;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        position = particle->position;
        actor_position = NODE_HEADER(actor_position)->position;
        actor_pos = actor_position;
        position->x.v = actor_pos->x.v;
        position->y.v = actor_pos->y.v;
        position->z.v = actor_pos->z.v;
        dungeon_2 = &reference_tile_object;
        if (get_sprite_attachment_vector(dungeon_2->source, dungeon_2,
                          (SVECTOR *)&effect->attachment_x, 0) != 0) {
            position->x.v += (s16)effect->attachment_x << 16;
            position->y.v += (s16)effect->attachment_y << 16;
            position->z.v += (s16)effect->attachment_z << 16;
        }
        sprite = particle->sprite;
        sprite->scale_y = 0x80;
        sprite->scale_x = 0x80;
        sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
        sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
        countdown->part = tint_particle_sprite_source.part;
        sprite->source = &countdown->part;
        return;

    case TINT_PARTICLES_TINT_TARGET:
        if (effect->timer >= 13) {
            particle_index = 0;
            particle_script = advance_timed_effect_animation;
            spawn_tile = &reference_tile_object;
            world_offset = &view_reference_entity;
            do {
                particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (particle != 0) {
                    burst_tail = NODE_BODY(particle);
                    burst_tail->timer = 12;
                    particle->update_callback = particle_script;
                    register_node(particle, project_sprite_chain);
                    sprite = particle->sprite;
                    sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                    sprite->tpage_abr = BLEND_ADD_QUARTER;
                    if ((rand() & 1) == 0) {
                        sprite->flags |= SPRITE_FLIP_X;
                    }
                    position = particle->position;
                    if (get_sprite_attachment_vector(spawn_tile->source, spawn_tile, (SVECTOR *)&effect->attachment_x, 0) != 0) {
                        effect->attachment_x += world_offset->x.w.i;
                        effect->attachment_y += world_offset->y.w.i;
                        effect->attachment_z += world_offset->z.w.i;
                        if (particle_index != 0) {
                            burst_tail->timer = 8;
                            sprite->tpage_abr = BLEND_ADD;
                            sprite_rgb = rand();
                            bits = sprite_rgb & 0x3F;
                            component = effect->attachment_x;
                            component -= 0x20;
                            component += bits;
                            effect->attachment_x = component;
                            sprite_rgb = rand();
                            bits = sprite_rgb & 0x3F;
                            component = effect->attachment_y;
                            component -= 0x20;
                            component += bits;
                            effect->attachment_y = component;
                            sprite_rgb = rand();
                            bits = sprite_rgb & 0x3F;
                            component = effect->attachment_z;
                            component -= 0x20;
                            component += bits;
                            effect->attachment_z = component;
                        }
                    }
                    position->x.w.i = effect->attachment_x;
                    position->y.w.i = effect->attachment_y;
                    position->z.w.i = effect->attachment_z;
                    sprite = particle->sprite;
                    sprite->scale_x = sprite->scale_y = ONE;
                    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                    if (particle_index != 0) {
                        select_record_entry_and_value(sprite, high_particle_sprite_entries, 0);
                    } else {
                        select_record_entry_and_value(sprite, effect_sprite_sources, 0);
                    }
                }
                particle_index++;
            } while (particle_index < 4);
        }
        target_actor = primary_actor_record->creature.target;
        if (target_actor != 0) {
            target_actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            model_color = NODE_HEADER(target_actor)->sprite;
            model_color->color.c.r = ((effect->timer * 0x7F) / 16) - 0x80;
            fade = (16 - effect->timer) << 3;
            model_color->color.c.g = model_color->color.c.b = fade;
        }
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            effect->timer--;
            if (effect->timer >= 0) {
                return;
            }
        }
        effect->spell.phase = TINT_PARTICLES_WAIT_PARTS;
        return;

    case TINT_PARTICLES_WAIT_PARTS:
        if (tint_particle_effect_updated == 0) {
            target_actor = primary_actor_record->creature.target;
            if (target_actor != 0) {
                bits = 0xEFFFFFFF;
                particle_value = COLOR_NEUTRAL;
                component = target_actor->creature.state_flags;
                model_color = NODE_HEADER(target_actor)->sprite;
                component &= bits;
                target_actor->creature.state_flags = component;
                model_color->color.word = particle_value;
            }
            g_dungeon_status.active_actor = 0;
            reference_tile_object.depth_bias = 0; g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(effect);
            return;
        }
        tint_particle_effect_updated = 0;
    }
}
