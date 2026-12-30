#include "engine/scene.h"
#include "modules/dungeon_ovl_1852800.h"
#include "dungeon/effect/screen.h"
#include "shared/audio_commands.h"
/* Actor-relative motion effects, trailing particles, and rising and landing sprite sequences. */
#include "dungeon/spell/aqua_blade.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/effect/sprite/landing_entries.h"
#include "shared/sound_volume.h"
#include "shared/actor_property_flags.h"
#include "shared/dungeon_sprite_data.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/system.h"

#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/data.h"
#include "shared/direction.h"

enum {
    AQUA_SPARK_RISE = 0,
    AQUA_SPARK_EXPAND = 1,
    AQUA_SPARK_FALL = 2
};

/* Converts the grid coordinate to units of 64 and adds random modulo 64. */
static __inline__ s32 jitter_coordinate_64(s32 grid, s32 random) {
    return (grid << TILE_SHIFT) + random % TILE_SIZE;
}

/*
 * Converts the grid coordinate to units of 64 and adds random modulo 32 plus a centered offset of
 * 16.
 */
static __inline__ s32 jitter_coordinate_32(s32 grid, s32 random) {
    s32 scaled = grid << TILE_SHIFT;
    s32 jitter = random % 32 + 16;

    return scaled + jitter;
}

/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */
void (*const aqua_blade_entry)(TimedSpellBody *, ObjectPosition *) = update_aqua_blade_spell;

/* TimedSpellBody.effect.phase of the Aqua Blade spell. */
enum RisingSparksSpellPhase {
    RISING_SPARKS_BEGIN = 0,
    RISING_SPARKS_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the trail */
    RISING_SPARKS_TRAIL = 2, /* let the trail run for ten ticks, then play the CD cue or resume the paused stream */
    RISING_SPARKS_SPARKS = 3, /* wait 16 ticks; in the last ones throw sprites up */
    RISING_SPARKS_FINISH = 4, /* wait 33 ticks (not with the player off screen) and for the last part, do the damage, remove */
};

/* Aqua Blade uses a shared gray for its spark sprites. */
#define AQUA_SPARK_GRAY 0x606060 /* Tint the short sparks and the expanding spark at the top of its arc */

/* RisingLandingEffectBody.state controls the Aqua Blade homing trail in update_homing_trail_particle. */
enum AquaTrailState {
    AQUA_TRAIL_ARC = 0, /* Grow and curve toward the attachment until the animation pauses */
    AQUA_TRAIL_CLOSE_IN = 1, /* Move halfway to the attachment each tick while the animation goes on */
    AQUA_TRAIL_FINISHED = 2, /* The trail has been marked for removal after 28 ticks */
};

/* Runs a water spell once released: a trail particle, then sparks rising from the tile ahead of the player, then a
 * water attack on the player's target. */
void update_aqua_blade_spell(TimedSpellBody *body, ObjectPosition *position) {
    SVECTOR offsets;
    ActorRecord *caster_actor;
    ObjectNodeHeader *owner;
    ActorRecord *player;
    ObjectNodeHeader *particle;
    SpriteFrameState *sprite;
    RisingLandingEffectBody *particle_data;
    s32 remaining;
    s32 height;
    s32 color_or_roll;

    caster_actor = body->effect.caster;
    body->ticks_left--;
    owner = NODE_HEADER(caster_actor);

    switch (body->effect.phase) {
    case RISING_SPARKS_BEGIN:
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = NULL;
        position->x.v = owner->position->x.v;
        position->y.v = owner->position->y.v;
        position->z.v = owner->position->z.v;
        body->effect.phase++;

    /* fallthrough */
    case RISING_SPARKS_WAIT_RELEASE:
        if (!(*body->effect.context & ACTION_SPELL_RELEASED)) {
            return;
        }

        player = primary_actor_record;
        body->ticks_left = 10;
        player->action_data.halves.high--;
        player->tail.player.attack_spell_id = body->effect.spell_id;
        particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (particle != NULL) {
            if (get_sprite_attachment_offset(owner->sprite->source,
                                             owner->sprite, &offsets, 0) == NULL) {
                offsets.vx = offsets.vy = offsets.vz = 0;
            }
            particle_data = NODE_BODY(particle);
            particle->update_callback = update_homing_trail_particle;
            register_node(particle, project_sprite_chain);
            color_or_roll = 0x00800000;
            sprite = particle->sprite;
            particle->position->x.v = position->x.v = owner->position->x.v + (offsets.vx << 16);
            particle->position->y.v = position->y.v = owner->position->y.v + (offsets.vy << 16);
            particle->position->z.v = position->z.v = owner->position->z.v + (offsets.vz << 16);
            sprite->scale_x = sprite->scale_y = ONE / 2;
            sprite->tpage_abr = BLEND_ADD;
            sprite->frame_entry = rising_sprite_entries;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->source = rising_sprite_entries->source;
            color_or_roll |= 0x8080u;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = COLOR_NEUTRAL;
            particle_data->owner = body;
            particle_data->state = AQUA_TRAIL_ARC;
        }
        body->effect.phase++;
        return;

    case RISING_SPARKS_TRAIL:
        if (body->ticks_left > 0) {
            return;
        }
        if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        } else {
            play_sound_if_enabled(AUDIO_RESUME_CD);
        }
        body->ticks_left = 16;
        body->effect.phase++;
        return;

    case RISING_SPARKS_SPARKS:
        if (body->ticks_left < 3) {
            height = sample_terrain_surface_height(view_reference_entity.x.w.i, view_reference_entity.y.w.i,
                                                   view_reference_entity.z.w.i - 128);
            for (remaining = 1; remaining >= 0; remaining--) {
                particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    ObjectPosition *spark_x_transform;
                    ObjectPosition *spark_y_transform;
                    SpriteSourceEntry *sprite_template;

                    particle->update_callback = move_sprite_until_animation_ends;
                    register_node(particle, project_sprite_chain);
                    sprite = particle->sprite;
                    particle_data = NODE_BODY(particle);
                    color_or_roll = rand();
                    spark_x_transform = particle->position;
                    spark_x_transform->x.w.i =
                        jitter_coordinate_32(reference_tile_object.tile_x +
                                                 dir_step_x[primary_actor_record->creature.facing >> DIRECTION_SHIFT],
                                             color_or_roll);
                    color_or_roll = rand();
                    spark_y_transform = particle->position;
                    spark_y_transform->y.w.i =
                        jitter_coordinate_32(reference_tile_object.tile_y +
                                                 dir_step_y[primary_actor_record->creature.facing >> DIRECTION_SHIFT],
                                             color_or_roll);
                    sprite_template = NULL;
                    sprite_template = countdown_sprite_entries;
                    particle->position->z.w.i = height;
                    sprite->scale_x = ONE * 3 / 2;
                    sprite->scale_y = ONE * 2;
                    sprite->tpage_abr = BLEND_ADD_QUARTER;
                    sprite->frame_entry = countdown_sprite_entries;
                    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    sprite->source = countdown_sprite_entries->source;
                    sprite->frame_index = 0;
                    sprite->frame_ticks = 0;
                    sprite->color.word = AQUA_SPARK_GRAY;
                    particle_data->owner = body;
                    particle_data->state = 0;
                }
            }

            for (remaining = 9; remaining >= 0; remaining--) {
                particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    ObjectPosition *rising_x_transform;
                    ObjectPosition *rising_y_transform;
                    SpriteSourceEntry *sprite_template;

                    particle->update_callback = update_rising_landing_effect;
                    register_node(particle, project_sprite_chain);
                    sprite = particle->sprite;
                    particle_data = NODE_BODY(particle);
                    color_or_roll = rand();
                    rising_x_transform = particle->position;
                    rising_x_transform->x.w.i =
                        jitter_coordinate_64(reference_tile_object.tile_x +
                                                 dir_step_x[primary_actor_record->creature.facing >> DIRECTION_SHIFT],
                                             color_or_roll);
                    color_or_roll = rand();
                    rising_y_transform = particle->position;
                    rising_y_transform->y.w.i =
                        jitter_coordinate_64(reference_tile_object.tile_y +
                                                 dir_step_y[primary_actor_record->creature.facing >> DIRECTION_SHIFT],
                                             color_or_roll);
                    particle->position->z.w.i = height - (rand() & 0x1F);
                    sprite_template = NULL;
                    particle->position->velocity_z.v =
                        -0x1A0000 - (rand() << 2);
                    sprite->scale_x = sprite->scale_y = ONE / 2;
                    sprite->tpage_abr = BLEND_ADD;
                    sprite_template = directional_sprite_entries;
                    sprite->frame_entry = sprite_template;
                    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    sprite->source = sprite_template->source;
                    sprite->frame_index = 0;
                    sprite->frame_ticks = 0;
                    sprite->color.word = 0x101010;
                    particle_data->owner = body;
                    particle_data->state = AQUA_SPARK_RISE;
                }
            }
        }
        if (body->ticks_left > 0) {
            return;
        }
        body->ticks_left = 32;
        body->effect.phase++;
        return;

    case RISING_SPARKS_FINISH:
        if (!(reference_tile_object.flags & SPRITE_OFFSCREEN) && body->ticks_left >= 0) {
            return;
        }
        if (body->particle_flags & SPELL_PART_ALIVE) {
            body->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        apply_attack_power_and_element_effects(primary_actor_record->creature.target, 8,
                                               body->effect.variant, ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                               caster_actor->creature.facing, caster_actor, 2);
        g_dungeon_status.active_actor = NULL;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(body);
    }
}

/* Animates the trail sprite and draws it toward the player's attachment point, shedding particles. It grows during
 * the first seven ticks and again from tick 18, and is removed at tick 28. */
void update_homing_trail_particle(RisingLandingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 remaining;
    s32 count_or_span; /* last particle index, then the x distance covered, then |y now + y before| */
    SVECTOR attachment_offset;
    u16 start_pos[3];

    effect->timer++;
    effect->owner->particle_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    start_pos[0] = position->x.w.i;
    start_pos[1] = position->y.w.i;
    start_pos[2] = position->z.w.i;

    switch ((s16)effect->state) {
    default:
        break;
    case AQUA_TRAIL_ARC:
        if ((s16)effect->timer < 8) {
            sprite->scale_y += 0x78;
            sprite->scale_x = sprite->scale_y;
        }
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &attachment_offset, 0) !=
            NULL) {
            position->x.v += ((attachment_offset.vx + view_reference_entity.x.w.i) - position->x.w.i) << 14;
            position->y.v += ((attachment_offset.vy + view_reference_entity.y.w.i) - position->y.w.i) << 14;
            position->z.v += ((attachment_offset.vz + view_reference_entity.z.w.i) - position->z.w.i) << 14;
            position->z.v -= (rsin(((s16)effect->timer << 11) / 10) << 9);
        }
        if ((s16)effect->timer >= 10) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            effect->state++;
        }
        break;
    case AQUA_TRAIL_CLOSE_IN:
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &attachment_offset, 0) !=
            NULL) {
            position->x.v += ((attachment_offset.vx + view_reference_entity.x.w.i) - position->x.w.i) << 15;
            position->y.v += ((attachment_offset.vy + view_reference_entity.y.w.i) - position->y.w.i) << 15;
            position->z.v += ((attachment_offset.vz + view_reference_entity.z.w.i) - position->z.w.i) << 15;
        }
        if ((s16)effect->timer >= 18) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            sprite->scale_y += 0x50;
            sprite->scale_x = sprite->scale_y;
        }
        if ((s16)effect->timer >= 28) {
            s32 global_flags;
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            global_flags = object_flag_block.flags;
            global_flags |= OBJECT_REMOVE_PENDING;
            effect->state++;
            object_flag_block.flags = global_flags;
        }
        break;
    }

    effect->cell_u = ((effect->timer & 3) << 5) + 128;
    effect->cell_v = (((s16)effect->timer >> 2) << 5) + 128;

    if ((s16)effect->timer < 8) {
        count_or_span = 4;
    } else if (effect->timer >= 8 && effect->timer <= 12) {
        count_or_span = 0xC;
    } else {
        count_or_span = 3;
    }

    remaining = count_or_span;
    if (remaining >= 0) {
        void (*particle_callback)() = move_sprite_until_animation_ends;
        SpriteSourceEntry *particle_frame = &secondary_sprite;
        do {
            ObjectNodeHeader *spawn;
            spawn = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (spawn != NULL) {
                s32 x_offset;
                s32 z_jitter;
                void *particle_source;
                TimedSpellBody *parent;
                SpriteFrameState *particle_sprite;
                RisingLandingEffectBody *child;
                s32 target_y;
                s32 start_y;
                u16 start_y_bits;

                spawn->update_callback = particle_callback;
                register_node(spawn, project_sprite_chain);
                particle_sprite = spawn->sprite;
                count_or_span = abs((s16)position->x.w.i - (s16)start_pos[0]);
                child = NODE_BODY(spawn);
                if (count_or_span == 0) {
                    count_or_span = 1;
                }
                x_offset = rand() % count_or_span;
                spawn->position->x.w.i = ((((s16)position->x.w.i + (s16)start_pos[0]) >> 1) +
                                          x_offset - (count_or_span >> 1));
                target_y = position->y.w.i;
                start_y = (s16)start_pos[1];
                start_y_bits = start_pos[1];
                count_or_span = abs(target_y + start_y);
                if (count_or_span == 0) {
                    spawn->position->y.v = position->y.v;
                } else {
                    spawn->position->y.w.i =
                        (start_y_bits + ((target_y - start_y) * x_offset) / count_or_span);
                }
                spawn->position->x.v += (((rand() & 0x3FF) - 0x1FF) << 10);
                spawn->position->y.v += (((rand() & 0x3FF) - 0x1FF) << 10);
                z_jitter = rand();
                spawn->position->z.v = position->z.v + (((z_jitter & 0x3FF) - 0x1FF) << 10);
                particle_sprite->scale_x = particle_sprite->scale_y = ONE * 3 / 2;
                particle_sprite->tpage_abr = BLEND_ADD_QUARTER;
                particle_sprite->frame_entry = particle_frame;
                particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_source = particle_frame->source;
                particle_sprite->frame_index = 0;
                particle_sprite->frame_ticks = 0;
                particle_sprite->color.word = (0xC00000 | 0x6060);
                particle_sprite->source = particle_source;
                parent = effect->owner;
                child->state = 0;
                child->owner = parent;
            }
            remaining--;
        } while (remaining >= 0);
    }
}

/* Moves and animates a spell particle, keeps the spell marked as having live parts and removes the particle when its
 * animation ends. */
void move_sprite_until_animation_ends(RisingLandingEffectBody *particle, ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    s32 delta_y;
    s32 delta_z;
    TimedSpellBody *spell;

    delta_y = position->velocity_y.v;
    delta_z = position->velocity_z.v;
    position->x.v += position->velocity_x.v;
    position->y.v += delta_y;
    position->z.v += delta_z;

    spell = particle->owner;
    spell->particle_flags |= SPELL_PART_ALIVE;

    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(particle);
    }
}

/* Move a spark that rises, grows and falls; within 32 units of the ground it bursts into particles and is removed. */
void update_rising_landing_effect(RisingLandingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    RisingLandingEffectBody *particle_work;
    s16 ground_height;
    s32 particle_index;
    void *particle_source;
    s32 rise_random;
    s32 rise_velocity;
    s32 fall_random;
    s32 fall_velocity;
    u16 sprite_flags;
    void *sprite_source;
    void *landing_source;
    void *spell;
    SpriteFrameState *particle_sprite;
    TimedSpellBody *owner;
    ObjectNodeHeader *particle;

    owner = effect->owner;
    owner->particle_flags |= SPELL_PART_ALIVE;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->flags &= ~SPRITE_ANIM_DONE;
    }
    advance_sprite_animation_and_textures(sprite);
    switch ((s16)effect->state) {
    case AQUA_SPARK_RISE:
        position->z.v += position->velocity_z.v;
        rise_random = rand();
        rise_velocity = position->velocity_z.v + 0x1A000;
        rise_velocity += rise_random >> 1;
        position->velocity_z.v = rise_velocity;
        if (sprite->color.c.r < 0x40) {
            sprite->color.word += 0x40404;
        }
        if (position->velocity_z.v > 0) {
            sprite->frame_entry = landing_sprite_entries;
            sprite_source = landing_sprite_entries->source;
            sprite_flags = sprite->flags;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->scale_x = sprite->scale_y = ONE / 4;
            sprite->tpage_abr = 0;
            sprite->source = sprite_source;
            sprite->flags = sprite_flags | SPRITE_FLIP_Y;
            effect->timer = (rand() & 3) + 4;
            effect->state++;
            return;
        }
        break;
    case AQUA_SPARK_EXPAND:
        sprite->color.word = AQUA_SPARK_GRAY;
        sprite->scale_x += 0xC8;
        sprite->scale_y += 0xC8;
        effect->timer--;
        if ((s16)effect->timer <= 0) {
            effect->state++;
            return;
        }
        break;
    case AQUA_SPARK_FALL:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_entry = landing_sprite_entries;
            landing_source = landing_sprite_entries->source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->source = landing_source;
        }
        position->z.v += position->velocity_z.v;
        fall_random = rand();
        fall_velocity = position->velocity_z.v + 0x1C000;
        fall_velocity += fall_random >> 1;
        position->velocity_z.v = fall_velocity;
        if (sprite->color.c.r < COLOR_NEUTRAL_LEVEL) {
            sprite->color.word += 0x40404;
        }
        ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                      view_reference_entity.z.w.i - 128);
        if (position->z.w.i >= (ground_height - 32)) {
            for (particle_index = 4; particle_index >= 0; particle_index--) {
                particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    particle->update_callback = move_sprite_until_animation_ends;
                    register_node(particle, project_sprite_chain);
                    particle_sprite = particle->sprite;
                    particle->position->x.v =
                        position->x.v + (((rand() & 0x3FF) - 0x1FF) << 10);
                    particle->position->y.v =
                        position->y.v + (((rand() & 0x3FF) - 0x1FF) << 10);
                    particle->position->z.v =
                        position->z.v + (((rand() & 0x3FF) - 0x1FF) << 10);
                    particle->position->velocity_x.v =
                        (((rand() & 0x3FF) - 0x1FF) << 10);
                    particle->position->velocity_y.v =
                        (((rand() & 0x3FF) - 0x1FF) << 10);
                    particle_work = NODE_BODY(particle);
                    particle->position->velocity_z.v =
                        (0 - ((rand() & 0x3FF) << 8));
                    particle_sprite->scale_x = particle_sprite->scale_y = ONE * 3 / 4;
                    particle_sprite->tpage_abr = BLEND_ADD;
                    particle_sprite->frame_entry = homing_particle_sprite_entries;
                    particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_source = homing_particle_sprite_entries[0].source;
                    particle_sprite->frame_index = 0;
                    particle_sprite->frame_ticks = 0;
                    particle_sprite->color.word = 0x00C06060;
                    particle_sprite->source = particle_source;
                    spell = effect->owner;
                    particle_work->owner = spell;
                    particle_work->state = 0;
                }
            }
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
}
