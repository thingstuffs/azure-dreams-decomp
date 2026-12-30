#include "shared/sprite_part_command.h"
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "shared/audio_commands.h"
/* Particle rendering, timed display slots, and an actor tint and particle sequence. */
#include "dungeon/spell/flay_finger.h"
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

TintParticleSequenceCallback const flay_finger_entry = update_flay_finger_spell;
const RectTable high_particle_texture_rects = { { { 832, 320, 64, 64 }, { 832, 384, 64, 64 }, { 832, 448, 64, 64 }, { 896, 256, 64, 64 }, { 896, 320, 64, 64 }, { 896, 384, 64, 64 }, { 896, 448, 64, 64 }, { 832, 256, 64, 64 } } };

/* Fades a red-tinted sprite, adjusts its offset, and clears the owner's indexed slot when the
   countdown ends. */
void fade_tinted_display_sprite(FreeSlotDisplayEffectBody *effect, ObjectPosition *unused_position,
                                SpriteFrameState *sprite) {
    s32 shade;
    u16 frames_left;

    frames_left = effect->remaining - 1;
    shade = ((frames_left << 16) >> 9) / effect->fade_duration;
    tint_particle_effect_updated = 1;
    effect->remaining = frames_left;
    sprite->color.c.g = sprite->color.c.b = shade;
    sprite->color.c.r = shade + 0x10;
    if (sprite->depth_bias >= -6) {
        sprite->depth_bias -= 2;
    }
    if ((s16)effect->remaining <= 0) {
        effect->owner->slot_flags[effect->slot_index] = AFTERIMAGE_SLOT_FREE;
        NODE_MARK_REMOVE(effect);
    }
}

/* Draws the player into a free texture slot and leaves it as a red copy that fades; removes the owner when its timer ends. */
void spawn_red_player_afterimage(DisplaySpawnerEffectBody *owner) {
    s16 draw_origin[2];
    RectTable rect_table = high_particle_texture_rects;
    s16 slot;
    ObjectNodeHeader *effect;
    FreeSlotDisplayEffectBody *effect_work;
    SpriteFrameState *display;
    ObjectPosition *vector_src;
    ObjectPosition *vector_dst;

    for (slot = 0; slot < AFTERIMAGE_SLOT_COUNT; slot++) {
        if (owner->slot_flags[slot] == AFTERIMAGE_SLOT_FREE) {
            break;
        }
    }

    if (slot != AFTERIMAGE_SLOT_COUNT) {
        owner->slot_flags[slot] = AFTERIMAGE_SLOT_RESERVED;
        draw_origin[0] = rect_table.rect[slot].x + (rect_table.rect[slot].w >> 1);
        draw_origin[1] = rect_table.rect[slot].y + 0x30;
        draw_transformed_sprite_with_clip_rect(primary_actor_record, &rect_table.rect[slot], draw_origin,
                                               CLIP_CLEAR_BACKGROUND, CLIP_SET_PRIORITY);

        effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != NULL) {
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
            effect_work->part.rect.u0 = rect_table.rect[slot].x - 64;
            effect_work->part.rect.v0 = rect_table.rect[slot].y;
        }
    }

    if (--owner->timer <= 0) {
        NODE_MARK_REMOVE(owner);
    }
}

/* Creates the spawner of red player afterimages, which works for 11 ticks. */
void create_red_player_afterimage_spawner(SpellEffectHeader *owner, ObjectPosition *unused_position,
                                          SpriteFrameState *unused_sprite) {
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    DisplaySpawnerEffectBody *body;
    ObjectPosition *source_position;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        body->timer = 11;
        body->source_owner = owner;
        object->update_callback = &spawn_red_player_afterimage;
        register_node(object, project_sprite_chain);
        sprite = object->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        source_position = NODE_HEADER(owner)->position;
        position = object->position;
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        position->z.v = source_position->z.v;
        sprite = object->sprite;
        sprite->scale_y = 0;
        sprite->scale_x = 0;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        body->part = tint_particle_sprite_data;
        sprite->source = &body->part;
    }
}

/*
 * Projects linked points and queues shaded tiles with draw-mode packets.
 */
s32 draw_brightness_scaled_point_chain(PointRecord *first_point, ObjectPosition *first_position,
                                       SpriteFrameState *unused_sprite) {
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
            tile->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, draw_page, NULL);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != NULL) {
            point = NODE_BODY(next_node);
            position = next_node->position;
            continue;
        }

        break;
    }

    render_state->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Fade the point as it rises and remove it when its brightness runs out. */
void raise_and_fade_point(PointRecord *point, ObjectPosition *position) {
    position->z.v -= WORLD_UNITS(3) / 2;
    tint_particle_effect_updated = 1;
    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Spawn a rising, fading point at the parent's offset with -8 to +7 units of jitter in X and Y and -16 to +15 in Z. */
void spawn_rising_point_near_parent(ObjectNodeHeader *parent_node, s32 direction, s32 color, s32 brightness,
                                    s16 x_offset, s16 y_offset, s16 z_offset) {
    ObjectNodeHeader *spawned;
    PointRecord *point;
    s32 jitter;

    spawned = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent_node->next);
    if (spawned != NULL) {
        spawned->update_callback = raise_and_fade_point;
        jitter = rand();
        spawned->position->x.w.i =
            (u16)(parent_node->position->x.w.i +
                  (jitter & 0xF) + (x_offset - 8));
        jitter = rand();
        spawned->position->y.w.i =
            (u16)(parent_node->position->y.w.i +
                  (jitter & 0xF) + (y_offset - 8));
        point = NODE_BODY(spawned);
        jitter = rand();
        spawned->position->z.w.i =
            (u16)(parent_node->position->z.w.i +
                  (jitter & 0x1F) + (z_offset - 0x10));
        point->direction = direction;
        point->brightness = brightness;
        register_node(spawned, draw_brightness_scaled_point_chain);
        point->color = color;
    }
}

/* Grow and rotate the sprite each tick, signal activity and request removal when the countdown ends. */
void expand_rotating_countdown_sprite(PackedSpriteEffectBody *countdown_state, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    s32 remaining_ticks;

    countdown_state->remaining--;
    sprite->scale_x += 0x320;
    sprite->scale_y += 0x320;
    sprite->angle_z += 0x190;
    remaining_ticks = countdown_state->remaining;
    tint_particle_effect_updated = 1;
    if (remaining_ticks <= 0) {
        NODE_MARK_REMOVE(countdown_state);
    }
}

// Decrement the object's timer, advance its sprite animation, and set expiry flags when the timer runs out.
void update_timed_tint_animation(TintAnimationBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    tint_particle_effect_updated = 1;
    body->timer--;
    advance_sprite_animation_and_textures(sprite);
    if (body->timer <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Signal activity each tick and mark the packed sprite for removal when its countdown expires. */
void tick_packed_sprite_countdown(PackedSpriteEffectBody *body) {
    tint_particle_effect_updated = 1;
    body->remaining--;
    if (body->remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Create an object with copied position and packed data, and initialize its rendering state. */
PackedSpriteEffectBody *create_packed_sprite_effect(SpellEffectHeader *source, ObjectPosition *unused_position,
                                                    SpriteFrameState *unused_sprite,
                                                    const SpritePartTexture *packed_data, s32 blend_mode, s32 scale_x,
                                                    s32 scale_y, s32 red) {
    s16 blend_mode_copy;
    ObjectPosition *position;
    SpriteFrameState *render_state;
    PackedSpriteEffectBody *body;
    ObjectNodeHeader *object;
    ObjectPosition *source_position;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        body->remaining = 0x3C;
        object->update_callback = &tick_packed_sprite_countdown;
        register_node(object, project_sprite_chain);
        render_state = object->sprite;
        render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        blend_mode_copy = blend_mode;
        render_state->tpage_abr = blend_mode_copy << TPAGE_BLEND_SHIFT;
        render_state->flags |= SPRITE_HIDDEN;
        source_position = NODE_HEADER(source)->position;
        position = object->position;
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        position->z.v = source_position->z.v;
        render_state = object->sprite;
        render_state->scale_x = scale_x;
        render_state->scale_y = scale_y;
        render_state->color.c.g = render_state->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_state->color.c.r = red;
        body->part = *packed_data;
        render_state->source = &body->part;
        return body;
    } else {
        return NULL;
    }
}

/* Masks the random value to seven bits and forces bits 0x60 in the result. */
static __inline__ u8 particle_brightness_from_random(s32 random_bits) {
    return (random_bits & 0x7F) | 0x60;
}

/* spell.phase of the spell. */
enum TintParticlesPhase {
    TINT_PARTICLES_BEGIN = 0, /* create the two image layers */
    TINT_PARTICLES_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then start the player's red afterimages and draw both layers */
    /* Charge for 20 ticks. On counts 10 through 1, emit rising red points and sparks at the player's attachment
     * point. */
    TINT_PARTICLES_CHARGE = 2,
    TINT_PARTICLES_TINT_TARGET = 3, /* tint the target for 17 ticks, show more sparks at the player in the first four; no damage; with the player off screen go on at once */
    TINT_PARTICLES_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

/* Charge counts down before its cues. Target tint counts down afterwards. */
enum TintParticleCue {
    TINT_CHARGE_TICKS = 20,
    TINT_SOUND_AT = 19,
    TINT_SPIN_AT = 11,
    TINT_MIDPOINT_LIMIT = 6,
    TINT_TARGET_START = 16,
    TINT_LAST_BURST_AT = 13
};

enum {
    TINT_POINT_COUNT = 4,
    TINT_SPRITE_COUNT = 4,
    TINT_CHARGE_BURST_TICKS = 8,
    TINT_TARGET_DEFAULT_TICKS = 12,
    TINT_TARGET_SPARK_TICKS = 8,
    TINT_SPIN_TICKS = 6,
    TINT_POINT_COLOR = 0x002020F0,
    TINT_RED_RANGE = 0xFF - COLOR_NEUTRAL_LEVEL,
    TINT_FADE_STEP = COLOR_NEUTRAL_LEVEL / TINT_TARGET_START,
    TINT_PLAYER_BIAS = 6,
    TINT_SPIN_BIAS = 8,
    TINT_SPIN_SCALE = ONE / 32,
    TINT_OVERLAY_SCALE = ONE * 7 / 8,
    TINT_OVERLAY_COLOR = 0x00E0E0E0  /* The constructor uses just the low byte for red. */
};

enum {
    TINT_CLIP_X = 832,
    TINT_CLIP_Y = 256,
    TINT_CLIP_SIZE = 64
};

static __inline__ void randomize_tint_flip(SpriteFrameState *sprite) {
    if ((rand() & 1) == 0) {
        sprite->flags |= SPRITE_FLIP_X;
    }
}

/* The lookup never writes the SVECTOR pad, which overlaps previous_x. */
static __inline__ s32 read_tint_attachment(TintParticleSequence *effect, SpriteFrameState *sprite) {
    return get_sprite_attachment_vector(sprite->source, sprite,
                                        (SVECTOR *)&effect->attachment_x, 0) != NULL;
}

enum TintLayer { TINT_LAYER_CLEARING, TINT_LAYER_OVERLAY };

static __inline__ void draw_tint_layer(TintParticleSequence *effect, enum TintLayer layer) {
    RECT clip;
    SignedPair16 center;

    clip.x = TINT_CLIP_X;
    clip.y = TINT_CLIP_Y;
    clip.w = TINT_CLIP_SIZE;
    clip.h = TINT_CLIP_SIZE;
    center.x = clip.x + clip.w / 2;
    center.y = clip.y + clip.h / 2;

    if (layer == TINT_LAYER_CLEARING) {
        draw_transformed_sprite_with_clip_rect(effect->clearing_display, &clip, &center, CLIP_CLEAR_BACKGROUND,
                                               CLIP_SET_PRIORITY);
    } else {
        draw_transformed_sprite_with_clip_rect(effect->overlay_display, &clip, &center, CLIP_KEEP_BACKGROUND,
                                               CLIP_SET_PRIORITY);
    }
}

enum TintOrigin { TINT_ATTACHMENT, TINT_MIDPOINT };

static __inline__ void place_tint_spark(ObjectPosition *particle_pos, ObjectPosition *player_origin,
                                        TintParticleSequence *effect, enum TintOrigin origin) {
    if (origin == TINT_MIDPOINT) {
        particle_pos->x.w.i = effect->midpoint_x;
        particle_pos->y.w.i = effect->midpoint_y;
        particle_pos->z.w.i = effect->midpoint_z;
    } else {
        particle_pos->x.w.i = effect->attachment_x;
        particle_pos->y.w.i = effect->attachment_y;
        particle_pos->z.w.i = effect->attachment_z;
    }
    particle_pos->x.w.i += player_origin->x.w.i;
    particle_pos->y.w.i += player_origin->y.w.i;
    particle_pos->z.w.i += player_origin->z.w.i;
}

typedef void (*TintAnimationCallback)(TintAnimationBody *, ObjectPosition *, SpriteFrameState *);

static __inline__ SpriteFrameState *start_tint_animation(ObjectNodeHeader *particle,
                                                         s32 ticks, TintAnimationCallback update) {
    TintAnimationBody *animation = NODE_BODY(particle);

    animation->timer = ticks;
    particle->update_callback = update;
    register_node(particle, project_sprite_chain);
    return particle->sprite;
}

static __inline__ void set_tint_brightness(SpriteFrameState *sprite, u32 brightness) {
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
}

/* Scatter by -32 through +31 world units during the target tint. */
static __inline__ s32 scatter_tint_axis(s32 coordinate, u32 random_bits) {
    coordinate -= 32;
    coordinate += random_bits & 0x3F;
    return coordinate;
}

/* The point spawner adds its own scatter and the player's world position. */
static __inline__ void spawn_tint_point(TintParticleSequence *effect, enum TintOrigin origin,
                                        u32 brightness) {
    spawn_rising_point_near_parent(NODE_HEADER(primary_actor_record),
                                   effect->facing, TINT_POINT_COLOR, brightness,
                                   origin == TINT_MIDPOINT ? effect->midpoint_x : effect->attachment_x,
                                   origin == TINT_MIDPOINT ? effect->midpoint_y : effect->attachment_y,
                                   origin == TINT_MIDPOINT ? effect->midpoint_z : effect->attachment_z);
}

/* Index zero is the double-size flash. The three sparks scatter less in X
 * and Y at the midpoint, with the same Z range at both origins. */
static __inline__ void init_tint_spark(ObjectNodeHeader *particle, TintParticleSequence *effect, enum TintOrigin origin,
                                       s32 particle_index, ObjectPosition *player_origin,
                                       TintAnimationCallback burst_callback, u32 brightness) {
    ObjectPosition *particle_pos;
    SpriteFrameState *sprite;

    /* BYTES: Storing BLEND_ADD directly gives the same value but other code. */
    u32 spark_blend = 0;

    if (particle == NULL) {
        return;
    }
    sprite = start_tint_animation(particle, TINT_CHARGE_BURST_TICKS, burst_callback);
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    particle_pos = particle->position;
    randomize_tint_flip(sprite);

    place_tint_spark(particle_pos, player_origin, effect, origin);
    if (particle_index != 0) {
        if (origin == TINT_MIDPOINT) {
            particle_pos->x.w.i += (rand() & 0xF) - 8;
            particle_pos->y.w.i += (rand() & 0xF) - 8;
        } else {
            particle_pos->x.w.i += (rand() & 0x1F) - 16;
            particle_pos->y.w.i += (rand() & 0x1F) - 16;
        }
        particle_pos->z.w.i += (rand() & 0x1F) - 16;
    }

    /* BYTES: selecting an entry leaves colour unchanged, but moving the stores changes code. */
    sprite = particle->sprite;
    if (particle_index != 0) {
        spark_blend = BLEND_ADD;
        sprite->tpage_abr = spark_blend;
        sprite->scale_x = sprite->scale_y = ONE;
        if (origin == TINT_MIDPOINT) {
            set_tint_brightness(sprite, brightness);
        }
        select_record_entry_and_value(sprite, &timed_projectile_sprite_entries, 0);
    } else {
        sprite->scale_x = sprite->scale_y = ONE * 2;
        sprite->tpage_abr = BLEND_ADD;
        if (origin == TINT_MIDPOINT) {
            set_tint_brightness(sprite, brightness);
        }
        select_record_entry_and_value(sprite, high_particle_sprite_entries, 0);
    }
    if (origin == TINT_ATTACHMENT) {
        set_tint_brightness(sprite, brightness);
    }
}

/* Keep the full player position if the attachment lookup returns null. */
static __inline__ void position_tint_spin(TintParticleSequence *effect, ObjectPosition *particle_pos) {
    ObjectPosition *actor_pos = NODE_HEADER(primary_actor_record)->position;

    particle_pos->x.v = actor_pos->x.v;
    particle_pos->y.v = actor_pos->y.v;
    particle_pos->z.v = actor_pos->z.v;

    if (read_tint_attachment(effect, &reference_tile_object)) {
        particle_pos->x.v += WORLD_UNITS((s16)effect->attachment_x);
        particle_pos->y.v += WORLD_UNITS((s16)effect->attachment_y);
        particle_pos->z.v += WORLD_UNITS((s16)effect->attachment_z);
    }
}

/* Flay Finger leaves red afterimages and sparks on the player, then fades
 * the target from red to neutral. The player's attack sequence handles damage. */
void update_flay_finger_spell(TintParticleSequence *effect, ObjectPosition *position,
                              SpriteFrameState *sprite) {
    ObjectNodeHeader *particle;
    ObjectPosition *particle_pos;
    SpriteFrameState *particle_sprite;
    ObjectPosition *player_origin;
    s32 particle_index;
    /* BYTES: Random bits, or the brightness made from them. Two locals compile to other code. */
    u32 brightness_or_random;
    ActorRecord *target_actor;
    SpriteFrameState *target_sprite;

    effect->tick++;
    switch (effect->spell.phase) {
    case TINT_PARTICLES_BEGIN:
        /* Prepare both hidden layers before the attack is released. */
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = NULL;
        reference_tile_object.depth_bias = TINT_PLAYER_BIAS;
        effect->clearing_display = create_packed_sprite_effect(
            &effect->spell, position, sprite, tint_particle_display_a_source, BLEND_RATE_ADD, ONE, ONE, COLOR_NEUTRAL);
        effect->overlay_display = create_packed_sprite_effect(
            &effect->spell, position, sprite, tint_particle_display_b_source, BLEND_RATE_SUBTRACT, TINT_OVERLAY_SCALE,
            TINT_OVERLAY_SCALE, TINT_OVERLAY_COLOR);
        tint_particle_effect_updated = 1;
        effect->spell.phase++;
        /* fallthrough */
    case TINT_PARTICLES_WAIT_RELEASE: {
        ActorRecord *casting_player;

        if ((*effect->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }

        /* Let the attack sequence use this spell and start the afterimages. */
        casting_player = primary_actor_record;
        effect->timer = TINT_CHARGE_TICKS;
        casting_player->action_data.halves.high--;
        casting_player->tail.player.attack_spell_id = effect->spell.spell_id;
        effect->facing = primary_actor_record->creature.facing;
        effect->spell.phase++;
        create_red_player_afterimage_spawner(&effect->spell, position, sprite);

        /* Queue both layers in one texture slot. The later packet is drawn first: the clearing layer, then
         * the overlay. */
        if (effect->overlay_display != NULL) {
            draw_tint_layer(effect, TINT_LAYER_OVERLAY);
        }
        if (effect->clearing_display != NULL) {
            draw_tint_layer(effect, TINT_LAYER_CLEARING);
        }
        return;
    }

    case TINT_PARTICLES_CHARGE: {
        PackedSpriteEffectBody *countdown;

        /* Expiry sets up the fade. Its first tick runs on the next update. */
        effect->timer--;
        if (effect->timer <= 0) {
            effect->timer = TINT_TARGET_START;
            effect->spell.phase++;
        }

        if (effect->timer == TINT_SOUND_AT) {
            if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            } else {
                play_sound_if_enabled(AUDIO_RESUME_CD);
            }
        }

        /* On counts 10 through 1, follow the player at attachment zero. */
        if (effect->timer < TINT_SPIN_AT &&
            read_tint_attachment(effect, &reference_tile_object)) {
            TintAnimationCallback burst_callback;

            /* Try four fading red points, then a flash and three sparks. */
            for (particle_index = 0; particle_index < TINT_POINT_COUNT; particle_index++) {
                brightness_or_random = rand();
                brightness_or_random = particle_brightness_from_random(brightness_or_random);
                spawn_tint_point(effect, TINT_ATTACHMENT, brightness_or_random);
            }

            particle_index = 0;
            burst_callback = update_timed_tint_animation;
            player_origin = &view_reference_entity;
            brightness_or_random = COLOR_NEUTRAL_LEVEL;
            do {
                particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                init_tint_spark(particle, effect, TINT_ATTACHMENT,
                                particle_index, player_origin, burst_callback, brightness_or_random);
            } while (++particle_index < TINT_SPRITE_COUNT);

            /* On counts 5 through 1, fill the gap to the previous sample. */
            if (effect->timer < TINT_MIDPOINT_LIMIT) {
                effect->midpoint_x =
                    ((s16)effect->attachment_x + effect->previous_x) / 2;
                effect->midpoint_y =
                    ((s16)effect->attachment_y + effect->previous_y) / 2;
                effect->midpoint_z =
                    ((s16)effect->attachment_z + effect->previous_z) / 2;

                for (particle_index = 0; particle_index < TINT_POINT_COUNT; particle_index++) {
                    brightness_or_random = rand();
                    brightness_or_random = particle_brightness_from_random(brightness_or_random);
                    spawn_tint_point(effect, TINT_MIDPOINT, brightness_or_random);
                }

                particle_index = 0;
                burst_callback = update_timed_tint_animation;
                player_origin = &view_reference_entity;
                brightness_or_random = COLOR_NEUTRAL_LEVEL;
                do {
                    particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                    init_tint_spark(particle, effect, TINT_MIDPOINT,
                                    particle_index, player_origin, burst_callback, brightness_or_random);
                } while (++particle_index < TINT_SPRITE_COUNT);
            }

            /* Save only successful samples, after using the previous one. */
            effect->previous_x = effect->attachment_x;
            effect->previous_y = effect->attachment_y;
            effect->previous_z = effect->attachment_z;
        }

        /* The rotating flash starts one tick before the trail of sparks. */
        if (effect->timer != TINT_SPIN_AT) {
            return;
        }
        particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (particle == NULL) {
            return;
        }

        countdown = NODE_BODY(particle);
        countdown->remaining = TINT_SPIN_TICKS;
        particle->update_callback = &expand_rotating_countdown_sprite;
        register_node(particle, project_sprite_chain);

        particle_sprite = particle->sprite;
        particle_sprite->tpage_abr = BLEND_ADD;
        particle_sprite->depth_bias = TINT_SPIN_BIAS;
        particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        particle_pos = particle->position;
        position_tint_spin(effect, particle_pos);

        particle_sprite = particle->sprite;
        particle_sprite->scale_y = TINT_SPIN_SCALE;
        particle_sprite->scale_x = TINT_SPIN_SCALE;
        set_tint_brightness(particle_sprite, COLOR_NEUTRAL_LEVEL);
        countdown->part = tint_particle_sprite_source.part;
        particle_sprite->source = &countdown->part;
        return;
    }

    case TINT_PARTICLES_TINT_TARGET:
        /* On counts 16 through 13, sample the player separately for each sprite. */
        if (effect->timer >= TINT_LAST_BURST_AT) {
            TintAnimationCallback tint_callback;
            SpriteFrameState *tint_reference_sprite;

            particle_index = 0;
            tint_callback = update_timed_tint_animation;
            tint_reference_sprite = &reference_tile_object;
            player_origin = &view_reference_entity;
            do {
                particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (particle != NULL) {
                    TintAnimationBody *animation = NODE_BODY(particle);

                    particle_sprite = start_tint_animation(particle, TINT_TARGET_DEFAULT_TICKS, tint_callback);
                    particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_sprite->tpage_abr = BLEND_ADD_QUARTER;
                    randomize_tint_flip(particle_sprite);
                    particle_pos = particle->position;

                    if (read_tint_attachment(effect, tint_reference_sprite)) {
                        effect->attachment_x += player_origin->x.w.i;
                        effect->attachment_y += player_origin->y.w.i;
                        effect->attachment_z += player_origin->z.w.i;
                        if (particle_index != 0) {
                            animation->timer = TINT_TARGET_SPARK_TICKS;
                            particle_sprite->tpage_abr = BLEND_ADD;
                            brightness_or_random = rand();
                            effect->attachment_x =
                                scatter_tint_axis(effect->attachment_x, brightness_or_random);
                            brightness_or_random = rand();
                            effect->attachment_y =
                                scatter_tint_axis(effect->attachment_y, brightness_or_random);
                            brightness_or_random = rand();
                            effect->attachment_z =
                                scatter_tint_axis(effect->attachment_z, brightness_or_random);
                        }
                    }

                    /* A failed lookup still uses the stored coordinates. */
                    particle_pos->x.w.i = effect->attachment_x;
                    particle_pos->y.w.i = effect->attachment_y;
                    particle_pos->z.w.i = effect->attachment_z;

                    particle_sprite = particle->sprite;
                    particle_sprite->scale_x = particle_sprite->scale_y = ONE;
                    set_tint_brightness(particle_sprite, COLOR_NEUTRAL_LEVEL);
                    if (particle_index != 0) {
                        select_record_entry_and_value(particle_sprite, high_particle_sprite_entries, 0);
                    } else {
                        select_record_entry_and_value(particle_sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
                    }
                }
            } while (++particle_index < TINT_SPRITE_COUNT);
        }

        /* Suppress status tint during the fade. The red byte wraps from a
         * negative value into the range 255 down to 128 as green and blue rise. */
        target_actor = primary_actor_record->creature.target;
        if (target_actor != NULL) {
            s32 fade;

            target_actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            target_sprite = NODE_HEADER(target_actor)->sprite;
            target_sprite->color.c.r =
                ((effect->timer * TINT_RED_RANGE) / TINT_TARGET_START) - COLOR_NEUTRAL_LEVEL;
            fade = (TINT_TARGET_START - effect->timer) * TINT_FADE_STEP;
            target_sprite->color.c.g = target_sprite->color.c.b = fade;
        }

        /* Skip the rest of the fade if the player is off screen. */
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            effect->timer--;
            if (effect->timer >= 0) {
                return;
            }
        }
        effect->spell.phase = TINT_PARTICLES_WAIT_PARTS;
        return;

    case TINT_PARTICLES_WAIT_PARTS:
        /* The timed layers, points and sprites signal even on their last tick.
         * Restore the current target once an update passes without a signal. */
        if (tint_particle_effect_updated == 0) {
            target_actor = primary_actor_record->creature.target;
            if (target_actor != NULL) {
                target_actor->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
                target_sprite = NODE_HEADER(target_actor)->sprite;
                target_sprite->color.word = COLOR_NEUTRAL;
            }
            g_dungeon_status.active_actor = NULL;
            reference_tile_object.depth_bias = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(effect);
            return;
        }
        tint_particle_effect_updated = 0;
    }
}
