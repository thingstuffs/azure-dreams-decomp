#include "engine/graphics/sprite_animation.h"
#include "dungeon/spell/neabrid.h"
#include "shared/sprite_source.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_property_flags.h"
#include "dungeon/actor/ability_eligibility.h"
/* A water attack spell: the flight to the target tile with its trail of fading sprites, the falling drops and the
 * hit. */
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/vector.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/particle.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "shared/spell_ids.h"

/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */
void (*const neabrid_entry)(TimedSpellBody *, ObjectPosition *) = update_neabrid_spell;

/* SpellEffectHeader.phase of update_neabrid_spell. */
enum DelayedSpritePhase {
    DELAYED_SPRITE_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim at the first actor ahead in
                                      * range, else at the caster's own tile */
    DELAYED_SPRITE_FLY = 1, /* eight ticks to the target tile */
    DELAYED_SPRITE_ARRIVE = 2, /* twelve ticks; without a target go to WAIT_PARTS */
    DELAYED_SPRITE_DROP = 3, /* 20 ticks, every third a new sprite that falls and bursts */
    DELAYED_SPRITE_HIT = 4, /* hit the target after 13 ticks */
    DELAYED_SPRITE_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

static __inline__ s32 random_drop_offset(void) {
    s32 first = rand();
    s32 second = rand();
    s32 sum = (first & 0x1ff) + (second & 0x1ff) - 510;

    return (sum << 13) >> 1;
}

/* Values of DelayParticle.phase (brighten_accelerate_and_fade_effect). */
enum DelayEmitterPhase {
    DELAY_EMITTER_BRIGHTEN = 0, /* The drop animates and brightens in place before it falls */
    /* The drop falls faster each tick and sprays particles when its timer expires */
    DELAY_EMITTER_FALL_AND_BURST = 1,
    DELAY_EMITTER_FADE = 2, /* The spent emitter dims to black and disappears */
};

/* Values of DelayParticle.phase. */
enum DelayParticlePhase {
    /* Count down the random delay before registering the trail or impact spark for drawing */
    DELAY_PARTICLE_WAIT = 0,
    DELAY_PARTICLE_MOVE = 1, /* The spark drifts and fades */
};

/* Move the effect toward its target, emit particles, and apply the delayed target effect. */
void update_neabrid_spell(TimedSpellBody *self, ObjectPosition *motion) {
    ActorRecord *owner;
    SpriteFrameState *owner_sprite;
    ObjectNodeHeader *owner_object;
    ObjectNodeHeader *particle;
    DelayParticle *particle_data;
    SpriteFrameState *particle_or_target_sprite;
    u16 *cast_flags;
    SpriteSourceEntry *particle_entry;
    s16 state;
    s16 timer;
    s32 particle_index;
    s32 drop_offset;
    SVECTOR origin_offset;

    owner = self->effect.caster;
    owner_object = NODE_HEADER(owner);
    state = self->effect.phase;
    owner_sprite = NODE_HEADER(owner)->sprite;
    if (state != DELAYED_SPRITE_WAIT_RELEASE && state < DELAYED_SPRITE_WAIT_PARTS) {
        particle_index = 16;
        particle_entry = &secondary_sprite;
        for (; particle_index >= 0; particle_index--) {
            particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != NULL) {
                particle_data = NODE_BODY(particle);
                particle_or_target_sprite = particle->sprite;
                particle->update_callback = update_delayed_fading_sprite;

                particle->position->x.v = motion->x.v +
                                          (((rand() & 0x1ff) - 255) << 13);
                particle->position->y.v = motion->y.v +
                                          (((rand() & 0x1ff) - 255) << 13);
                particle->position->z.v = motion->z.v +
                                          (((rand() & 0x1ff) - 255) << 11);

                particle_or_target_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_or_target_sprite->scale_x = particle_or_target_sprite->scale_y = ONE;
                particle_or_target_sprite->tpage_abr = BLEND_ADD_QUARTER;
                particle_or_target_sprite->frame_entry = particle_entry;
                particle_or_target_sprite->source = particle_entry->source;
                particle_or_target_sprite->frame_index = 0;
                particle_or_target_sprite->frame_ticks = 0;
                particle_or_target_sprite->color.word = 0x00F08080;
                particle_data->owner = self;
                particle_data->timer = rand() & 3;
                particle_data->fade_step = 24;
                particle_data->phase = DELAY_PARTICLE_WAIT;
            }
        }
    }

    switch (self->effect.phase) {
    case DELAYED_SPRITE_WAIT_RELEASE:
        cast_flags = self->effect.context;
        if ((*cast_flags & ACTION_SPELL_RELEASED) == 0)
            return;
        if ((owner->creature.target =
                 scan_actor_along_heading(owner, owner_sprite->tile_x, owner_sprite->tile_y, owner->creature.facing,
                                          get_spell_range(SPELL_NEABRID))) == NULL) {
            owner->creature.target_tile_x = owner_sprite->tile_x;
            owner->creature.target_tile_y = owner_sprite->tile_y;
        } else {
            particle_or_target_sprite = NODE_HEADER(owner->creature.target)->sprite;
            owner->creature.target_tile_x = particle_or_target_sprite->tile_x;
            owner->creature.target_tile_y = particle_or_target_sprite->tile_y;
        }
        if (get_sprite_attachment_offset(owner_object->sprite->source,
                                         owner_object->sprite, &origin_offset, 0) == NULL) {
            origin_offset.vx = origin_offset.vy = origin_offset.vz = 0;
        }
        motion->x.w.i = owner_object->position->x.w.i + origin_offset.vx;
        motion->y.w.i = owner_object->position->y.w.i + origin_offset.vy;
        motion->z.w.i = owner_object->position->z.w.i + origin_offset.vz;
        self->ticks_left = 8;
        motion->velocity_x.w.i = (owner->creature.target_tile_x * TILE_SIZE) - ((u16)motion->x.w.i - TILE_SIZE / 2);
        motion->velocity_x.v /= self->ticks_left;
        motion->velocity_y.w.i = (owner->creature.target_tile_y * TILE_SIZE) - ((u16)motion->y.w.i - TILE_SIZE / 2);
        motion->velocity_y.v /= self->ticks_left;
        motion->velocity_z.w.i = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                                               owner_object->position->z.w.i - 48) -
                                 ((u16)motion->z.w.i + 176);
        motion->velocity_z.v /= self->ticks_left;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        self->effect.phase++;
        return;

    case DELAYED_SPRITE_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        self->ticks_left--;
        if (self->ticks_left > 0)
            return;
        self->ticks_left = 12;
        self->effect.phase++;
        return;

    case DELAYED_SPRITE_ARRIVE:
        self->ticks_left--;
        if (self->ticks_left > 0)
            return;
        if (owner->creature.target == NULL) {
            self->ticks_left = 8;
            self->effect.phase = DELAYED_SPRITE_WAIT_PARTS;
            return;
        }
        self->ticks_left = 20;
        self->effect.phase++;
        return;

    case DELAYED_SPRITE_DROP:
        timer = self->ticks_left;
        if (timer % 3 == 0) {
            particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != NULL) {
                particle->update_callback = brighten_accelerate_and_fade_effect;
                register_node(particle, project_sprite_chain);
                particle_or_target_sprite = particle->sprite;

                drop_offset = random_drop_offset();
                particle->position->x.v = drop_offset + motion->x.v;

                drop_offset = random_drop_offset();
                particle->position->y.v = drop_offset + motion->y.v;

                particle->position->z.v = motion->z.v + WORLD_UNITS(16);
                particle->position->velocity_z.v = WORLD_UNITS(4);

                particle_or_target_sprite->scale_x = particle_or_target_sprite->scale_y = ONE * 5 / 8;
                particle_or_target_sprite->tpage_abr = BLEND_ADD;
                particle_or_target_sprite->frame_entry = landing_sprite_entries;
                particle_or_target_sprite->flags |= SPRITE_FLIP_Y | SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS;
                particle_or_target_sprite->source = landing_sprite_entries[0].source;
                particle_data = NODE_BODY(particle);
                particle_or_target_sprite->frame_index = 0;
                particle_or_target_sprite->frame_ticks = 0;
                particle_or_target_sprite->color.word = 0;
                particle_data->owner = self;
                particle_data->timer = 8;
                particle_data->phase = DELAY_EMITTER_BRIGHTEN;
            }
        }
        self->ticks_left--;
        if (self->ticks_left > 0)
            return;
        self->ticks_left = 13;
        self->effect.phase++;
        return;

    case DELAYED_SPRITE_HIT:
        self->ticks_left--;
        if (self->ticks_left > 0)
            return;
        if (owner->creature.target != NULL) {
            apply_attack_power_and_element_effects(owner->creature.target, 10, self->effect.variant,
                                                   ACTOR_ELEMENT_WATER, owner->creature.facing, owner, 2);
        }
        self->ticks_left = 16;
        self->effect.phase++;
        return;

    case DELAYED_SPRITE_WAIT_PARTS:
        timer = --self->ticks_left;
        if ((self->particle_flags & SPELL_PART_ALIVE) != 0) {
            self->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        if (timer > 0)
            return;
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(self);

        return;
    }
}

/* Waits for the effect delay, then moves and fades the sprite until it expires.
 * BUG: blue fades twice as fast as red and green and has no lower limit. In the sparks of Neabrid's hit it wraps below
 * zero, and they flash blue for five updates before they go out. The sparks of the trail begin with much more blue and
 * stay clean. */
void update_delayed_fading_sprite(DelayParticle *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    TimedSpellBody *owner;
    u8 shade;

    owner = effect->owner;
    owner->particle_flags |= SPELL_PART_ALIVE;
    switch (effect->phase) {
    case DELAY_PARTICLE_WAIT:
        effect->timer--;
        if (effect->timer <= 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase += 1;
        }
        break;

    case DELAY_PARTICLE_MOVE:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        advance_sprite_animation_and_textures(sprite);

        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }

        if (sprite->color.c.r <= effect->fade_step) {
            sprite->color.word = 0;
            NODE_MARK_REMOVE(effect);
            return;
        }

        shade = sprite->color.c.g - effect->fade_step;
        sprite->color.c.r = sprite->color.c.g = shade;
        sprite->color.c.b -= (u8)effect->fade_step * 2;
        break;
    }
}

/* Brightens and accelerates an effect, spawns particles, then fades it out. */
void brighten_accelerate_and_fade_effect(DelayParticle *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 phase;
    s32 z_velocity;
    s32 random;
    void *particle_source;
    s32 count_or_step;
    u8 bright_level;
    u8 fade_level;
    SpriteFrameState *particle_sprite;
    ObjectNodeHeader *particle;
    TimedSpellBody *owner;
    DelayParticle *particle_state;
    void (*update_callback)(DelayParticle *, ObjectPosition *, SpriteFrameState *);

    owner = effect->owner;
    owner->particle_flags |= SPELL_PART_ALIVE;
    phase = effect->phase;
    effect->timer--;
    switch (phase) {
    case DELAY_EMITTER_BRIGHTEN:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->color.c.r < 0x81) {
            bright_level = sprite->color.c.b + 0x20;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = bright_level;
        }
        if (effect->timer <= 0) {
            effect->timer = 16;
            effect->phase++;
            return;
        }
        return;
    case DELAY_EMITTER_FALL_AND_BURST:
        z_velocity = position->velocity_z.v + 0x8000;
        position->velocity_z.v = z_velocity;
        position->z.v += z_velocity;
        count_or_step = 0x14;
        if (effect->timer <= 0) {
            update_callback = update_delayed_fading_sprite;
            effect->phase++;
            do {
                particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    particle->update_callback = update_callback;
                    particle_sprite = particle->sprite;
                    particle->position->x.v = position->x.v;
                    particle->position->y.v = position->y.v;
                    random = rand();
                    particle->position->z.v = position->z.v + ((random & 0x1F) << 16);
                    random = rand();
                    particle->position->velocity_x.v =
                        (((random & 0xFFF) - 0x7FF) << 8);
                    random = rand();
                    particle->position->velocity_y.v =
                        (((random & 0xFFF) - 0x7FF) << 8);
                    particle_sprite->scale_x = particle_sprite->scale_y = ONE;
                    particle_sprite->tpage_abr = BLEND_ADD;
                    particle_sprite->frame_entry = fading_sprite_entries;
                    particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_source = fading_sprite_entries->source;
                    particle_sprite->frame_index = 0;
                    particle_sprite->frame_ticks = 0;
                    particle_sprite->color.word = COLOR_NEUTRAL;
                    particle_sprite->source = particle_source;
                    particle_state = NODE_BODY(particle);
                    particle_state->timer = rand() & 3;
                    particle_state->fade_step = 0xC;
                    particle_state->phase = DELAY_PARTICLE_WAIT;
                    particle_state->owner = effect->owner;
                }
                count_or_step -= 1;
            } while (count_or_step >= 0);
            return;
        }
        return;
    case DELAY_EMITTER_FADE:
        count_or_step = 0x10;
        if (count_or_step >= sprite->color.c.r) {
            sprite->color.word = 0;
            NODE_MARK_REMOVE(effect);
            return;
        }
        fade_level = sprite->color.c.b - 0x10;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_level;

        return;
    }
}
