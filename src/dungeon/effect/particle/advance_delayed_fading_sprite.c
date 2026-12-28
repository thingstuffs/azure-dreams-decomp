#include "engine/graphics/sprite_animation.h"
#include "modules/dungeon_ovl_185e800.h"
#include "shared/sprite_source.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_property_flags.h"
#include "dungeon/actor/ability_eligibility.h"
/* Targeted effect movement, delayed sprite fading, and accelerating particle emission. */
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
void (*const dungeon_185e800_entry)(TimedSpellBody *, ObjectPosition *) = update_neabrid_spell;

/* SpellEffectHeader.phase of run_delayed_sprite_projectile. */
enum DelayedSpritePhase {
    DELAYED_SPRITE_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim at the first actor ahead */
    DELAYED_SPRITE_FLY = 1, /* eight ticks to the target tile */
    DELAYED_SPRITE_ARRIVE = 2, /* twelve ticks; without a target go to WAIT_PARTS */
    DELAYED_SPRITE_DROP = 3, /* 20 ticks, every third a new sprite that falls and bursts */
    DELAYED_SPRITE_HIT = 4, /* hit the target after 13 ticks */
    DELAYED_SPRITE_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Move the effect toward its target, emit particles, and apply the delayed target effect. */
void update_neabrid_spell(TimedSpellBody *self, ObjectPosition *motion)
{
    ActorRecord *owner;
    SpriteFrameState *owner_record;
    ObjectNodeHeader *owner_object;
    ObjectNodeHeader *particle;
    DelayParticle *particle_data;
    SpriteFrameState *child_data;
    u16 *context;
    SpriteSourceEntry *particle_texture;
    s16 state;
    s16 timer;
    s32 random_sample;
    u32 state_index;
    s32 particles_left;
    s32 spawn_coord;
    u32 color;
    SVECTOR origin_offset;

    owner = self->effect.caster;
    owner_object = NODE_HEADER(owner);
    state = self->effect.phase;
    owner_record = NODE_HEADER(owner)->sprite;
    if (state != DELAYED_SPRITE_WAIT_RELEASE && state < DELAYED_SPRITE_WAIT_PARTS) {
        particles_left = 16;
        particle_texture = &secondary_sprite;
        while (particles_left >= 0) {
            particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != 0) {
                particle_data = NODE_BODY(particle);
                child_data = particle->sprite;
                particle->update_callback = advance_delayed_fading_sprite;

                particle->position->x.v = motion->x.v +
                    (((rand() & 0x1ff) - 255) << 13);
                particle->position->y.v = motion->y.v +
                    (((rand() & 0x1ff) - 255) << 13);
                color = 0xf00000;
                particle->position->z.v = motion->z.v +
                    (((rand() & 0x1ff) - 255) << 11);

                child_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                child_data->scale_x = child_data->scale_y = ONE;
                child_data->tpage_abr = BLEND_ADD_QUARTER;
                child_data->frame_entry = particle_texture;
                child_data->source = particle_texture->source;
                color |= 0x8080;
                child_data->frame_index = 0;
                child_data->frame_ticks = 0;
                child_data->color.word = color;
                particle_data->owner = self;
                particle_data->timer = rand() & 3;
                particle_data->fade_step = 24;
                particle_data->phase = 0;
            }
            particles_left--;
        }
    }

    state = self->effect.phase;
    state_index = state;
    switch (state_index) {
    case DELAYED_SPRITE_WAIT_RELEASE:
        context = self->effect.context;
        if ((*context & ACTION_SPELL_RELEASED) == 0)
            return;
        if ((owner->creature.target = scan_actor_along_heading( owner, owner_record->tile_x, owner_record->tile_y,
            owner->creature.facing, get_spell_range(SPELL_NEABRID))) == 0) {
            owner->creature.target_tile_x = owner_record->tile_x;
            owner->creature.target_tile_y = owner_record->tile_y;
        } else {
            child_data = NODE_HEADER(owner->creature.target)->sprite;
            owner->creature.target_tile_x = child_data->tile_x;
            owner->creature.target_tile_y = child_data->tile_y;
        }
        if (get_sprite_attachment_offset(owner_object->sprite->source,
                          owner_object->sprite, &origin_offset, 0) == 0) {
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
        if (owner->creature.target == 0) {
            self->ticks_left = 8;
            self->effect.phase = DELAYED_SPRITE_WAIT_PARTS;
            return;
        }
        self->ticks_left = 20; self->effect.phase++;
        return;

    case DELAYED_SPRITE_DROP:
        timer = self->ticks_left;
        if (timer % 3 == 0) {
            particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != 0) {
                particle->update_callback = brighten_accelerate_and_fade_effect;
                register_node(particle, project_sprite_chain);
                child_data = particle->sprite;

                spawn_coord = rand();
                random_sample = rand();
                spawn_coord &= 0x1ff;
                spawn_coord += random_sample & 0x1ff;
                spawn_coord -= 510;
                spawn_coord <<= 13;
                spawn_coord >>= 1;
                spawn_coord += motion->x.v;
                particle->position->x.v = spawn_coord;

                spawn_coord = rand();
                random_sample = rand();
                spawn_coord &= 0x1ff;
                spawn_coord += random_sample & 0x1ff;
                spawn_coord -= 510;
                spawn_coord <<= 13;
                spawn_coord >>= 1;
                spawn_coord += motion->y.v;
                particle->position->y.v = spawn_coord;

                particle->position->z.v = motion->z.v + 0x100000;
                particle->position->velocity_z.v = WORLD_UNITS(4);

                child_data->scale_x = child_data->scale_y = ONE * 5 / 8;
                child_data->tpage_abr = BLEND_ADD;
                child_data->frame_entry = landing_sprite_entries;
                child_data->flags |= SPRITE_FLIP_Y | SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS;
                child_data->source = landing_sprite_entries[0].source;
                particle_data = NODE_BODY(particle);
                child_data->frame_index = 0;
                child_data->frame_ticks = 0;
                child_data->color.word = 0;
                particle_data->owner = self;
                particle_data->timer = 8;
                particle_data->phase = 0;
            }
        }
        self->ticks_left--;
        if (self->ticks_left > 0)
            return;
        self->ticks_left = 13; self->effect.phase++;
        return;

    case DELAYED_SPRITE_HIT:
        self->ticks_left--;
        if (self->ticks_left > 0)
            return;
        if (owner->creature.target != 0) {
            apply_attack_power_and_element_effects(owner->creature.target, 10, self->effect.variant, ACTOR_ELEMENT_WATER,
                          owner->creature.facing, owner, 2);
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
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(self);

        return;
    }
}

/* Waits for the effect delay, then moves and fades the sprite until it expires.
 * BUG: blue fades twice as fast as red and green and has no lower limit. In the sparks of Neabrid's hit it wraps below
 * zero, and they flash blue for five updates before they go out. The sparks of the trail begin with much more blue and
 * stay clean. */
void advance_delayed_fading_sprite(DelayParticle *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    TimedSpellBody *owner;
    u8 shade;

    owner = effect->owner;
    owner->particle_flags |= SPELL_PART_ALIVE;
    switch (effect->phase) {
    case 0:
        effect->timer--;
        if (effect->timer <= 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase += 1;
        }
        break;

    case 1:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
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
void brighten_accelerate_and_fade_effect(DelayParticle *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 color;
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
    void *particle_data;

    owner = effect->owner;
    owner->particle_flags |= SPELL_PART_ALIVE;
    phase = effect->phase;
    effect->timer--;
    switch (phase) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->color.c.r < 0x81) {
            bright_level = sprite->color.c.b + 0x20;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = bright_level;
        }
        if (effect->timer <= 0) {
            effect->timer = 0x10;
            effect->phase++;
            return;
        }
        return;
    case 1:
        z_velocity = motion->velocity_z.v + 0x8000;
        motion->velocity_z.v = z_velocity;
        motion->z.v += z_velocity;
        count_or_step = 0x14;
        if (effect->timer <= 0) {
            particle_data = advance_delayed_fading_sprite;
            effect->phase++;
            do {
                particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    particle->update_callback = particle_data;
                    particle_sprite = particle->sprite;
                    particle->position->x.v = motion->x.v;
                    particle->position->y.v = motion->y.v;
                    random = rand();
                    particle->position->z.v = motion->z.v + ((random & 0x1F) << 0x10);
                    random = rand();
                    particle->position->velocity_x.v =
                        (((random & 0xFFF) - 0x7FF) << 8);
                    random = rand();
                    color = 0x800000;
                    particle->position->velocity_y.v =
                        (((random & 0xFFF) - 0x7FF) << 8);
                    particle_sprite->scale_x = particle_sprite->scale_y = ONE;
                    particle_sprite->tpage_abr = BLEND_ADD;
                    particle_sprite->frame_entry = fading_sprite_entries;
                    particle_sprite->flags = particle_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                    particle_source = fading_sprite_entries->source;
                    color |= 0x8080;
                    particle_sprite->frame_index = 0;
                    particle_sprite->frame_ticks = 0;
                    particle_sprite->color.word = color;
                    particle_sprite->source = particle_source;
                    particle_state = NODE_BODY(particle);
                    particle_state->timer = rand() & 3;
                    particle_state->fade_step = 0xC;
                    particle_state->phase = 0;
                    particle_state->owner = effect->owner;
                }
                count_or_step -= 1;
            } while (count_or_step >= 0);
            return;
        }
        return;
    case 2:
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
