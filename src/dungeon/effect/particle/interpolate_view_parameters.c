#include "engine/graphics/sprite_animation.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
/* Expanding moving sprites and staged attachment, particle emission, and cleanup effects. */
#include "dungeon/effect/particle/interpolate_view_parameters.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/effect/particle.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "shared/direction.h"
#include "shared/actor_property_flags.h"
#include "dungeon/system.h"

void (*const dungeon_18e8800_entry)(AttachedProjectileSpellBody *, ObjectPosition *, SpriteFrameState *) = update_lablind_spell;
const SpriteDirectionSteps interpolation_direction_offsets = {{{32,0},{32,32},{0,32},{-32,32},{-32,0},{-32,65504},{0,65504},{32,65504}}};

#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/effect.h"

enum { LABLIND_EMISSION_MASK = 3 };
enum { LABLIND_PART_ACTIVE = 1 };
enum { LABLIND_PART_IDLE = 0 };

/* Moves, animates and enlarges a particle, and removes it when its lifetime ends or it is off screen. */
void drift_and_grow_particle(ExpandingParticleBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    position->x.v += body->velocity_x;
    position->y.v += body->velocity_y;
    moving_particle_effect_updated = LABLIND_PART_ACTIVE;
    position->z.v += body->velocity_z;
    advance_sprite_animation_and_textures(sprite);
    sprite->scale_x += 0x80;
    sprite->scale_y += 0x80;
    body->life--;
    if (body->life <= 0) {
        NODE_MARK_REMOVE(body);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(body);
    }
}

   /* Accelerate before moving, enlarge the sprite every tick and animate it every other tick. Remove it on expiry
    * or off screen. */
void advance_accelerating_particle(AcceleratingParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    effect->velocity_x += effect->accel_x;
    effect->velocity_y += effect->accel_y;
    effect->velocity_z += effect->accel_z;
    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;

    moving_particle_effect_updated = LABLIND_PART_ACTIVE;
    effect->timer++;
    if (!(effect->timer & 1)) {
        advance_sprite_animation_and_textures(sprite);
    }

    sprite->scale_x += 200;
    sprite->scale_y += 200;

    effect->life--;
    if (effect->life <= 0) {
        NODE_MARK_REMOVE(effect);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(effect);
    }
}



/* Values of DirectionalParticleChainBody.state in the LaBlind shot. */
enum LablindParticlePhase {
    LABLIND_FLY = 0, /* The spell flies forward trailing particles until it reaches a target or expires */
    /* After 41 ticks of bursts around the target, the spell tries to confuse it unless reflected */
    LABLIND_BURST = 1,
    LABLIND_WAIT_REMOVE = 2, /* Stop spawning particles and remove the effect when its final timer reaches 21 */
};

/* During the LaBlind burst the low bits of DirectionalParticleChainBody.timer schedule emissions. */
enum LablindEmission {
    LABLIND_REST_BEFORE_EMISSION = 0, /* Let the cycle wrap without emitting a particle before the next burst pair */
    LABLIND_EMIT_ACCELERATING = 1, /* Spawn a particle that adds acceleration to its velocity each tick */
    LABLIND_EMIT_EXPANDING = 2, /* Spawn a drifting particle that grows near the target */
    LABLIND_REST_AFTER_EXPANSION = 3, /* Pause emissions on the tick after spawning an expanding particle */
};

/* Flies a spell to the target trailing particles, bursts around the target and then tries to confuse it unless a
 * mirror catches the spell. */
void emit_particles_and_try_confusion(DirectionalParticleChainBody *effect, ObjectPosition *position) {
    s32 confusion_threshold;
    s32 duration;
    SpriteFrameState *sprite;
    ObjectPosition *target_position;
    ObjectPosition *particle_pos;
    AcceleratingParticleBody *particle_state;
    ExpandingParticleBody *expanding_state;
    ActorRecord *source;
    ObjectNodeHeader *particle;

    moving_particle_effect_updated = LABLIND_PART_ACTIVE;
    source = effect->caster;
    if (effect->state == LABLIND_FLY) {
        particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        particle_state = NODE_BODY(particle);
        if (particle != NULL) {
            particle_state->life = 0x1A;
            particle->update_callback = advance_accelerating_particle;
            register_node(particle, project_sprite_chain);
            sprite = particle->sprite;
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            particle_pos = particle->position;
            particle_pos->x.w.i = position->x.w.i + ((rand() & 0xF) - 8);
            particle_pos->y.w.i = position->y.w.i + ((rand() & 0xF) - 8);
            particle_pos->z.w.i = position->z.w.i + ((rand() & 7) - 4);
            particle_state->velocity_z = rand() - 0x20000;
            sprite = particle->sprite;
            sprite->scale_x = ONE;
            sprite->scale_y = ONE;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
            sprite->flags |= SPRITE_OWN_CLUT;
            select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
        }
        effect->timer--;
        if (effect->timer <= 0) {
            if (effect->has_target != 0) {
                effect->state = LABLIND_BURST;
                effect->timer = 0;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            } else {
                NODE_MARK_REMOVE(effect);
            }
        }
        if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i, position->z.w.i, effect->target) == 0) {
            position->x.v += effect->velocity_x;
            position->y.v += effect->velocity_y;
            position->z.v += effect->velocity_z;
        } else {
            NODE_MARK_REMOVE(effect);
            return;
        }
    }
    if (effect->state == LABLIND_BURST) {
        effect->timer++;
        if ((effect->timer & LABLIND_EMISSION_MASK) == LABLIND_EMIT_ACCELERATING) {
            particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            particle_state = NODE_BODY(particle);
            if (particle != NULL) {
                particle_state->life = 0x1A;
                particle->update_callback = advance_accelerating_particle;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_pos = particle->position;
                target_position = NODE_HEADER(effect->target)->position;
                particle_pos->x.w.i = target_position->x.w.i + ((rand() & 0x1F) - 0x10);
                particle_pos->y.w.i = target_position->y.w.i + ((rand() & 0x1F) - 0x10);
                particle_pos->z.w.i = target_position->z.w.i - (u8)((rand() & 0x1F) + 0x10);
                particle_state->velocity_x = rand() - 0x8000;
                particle_state->velocity_y = rand() - 0x8000;
                particle_state->velocity_z = (rand() - 0x40000) * 2;
                sprite = particle->sprite;
                sprite->scale_x = ONE;
                sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
                sprite->flags |= SPRITE_OWN_CLUT;
                select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
            }
        }
        if ((effect->timer & LABLIND_EMISSION_MASK) == LABLIND_EMIT_EXPANDING) {
            particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            expanding_state = NODE_BODY(particle);
            if (particle != NULL) {
                expanding_state->life = 0x14;
                particle->update_callback = drift_and_grow_particle;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                sprite->tpage_abr = 0;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_pos = particle->position;
                target_position = NODE_HEADER(effect->target)->position;
                particle_pos->x.w.i = target_position->x.w.i + ((rand() & 0x1F) - 0x10);
                particle_pos->y.w.i = target_position->y.w.i + ((rand() & 0x1F) - 0x10);
                particle_pos->z.w.i = target_position->z.w.i - (u8)((rand() & 0x3F) + 0x20);
                sprite = particle->sprite;
                sprite->scale_x = ONE / 2;
                sprite->scale_y = ONE / 2;
                expanding_state->velocity_z = rand() - 0x20000;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                sprite->clut = CLUT_ID(0, DUNGEON_EFFECT_CLUT_Y);
                sprite->flags |= SPRITE_OWN_CLUT;
                select_record_entry_and_value(sprite, directional_sprite_entries, 0);
            }
        }
        if (effect->timer >= 0x29) {
            effect->state = LABLIND_WAIT_REMOVE;
            effect->timer = 0;
            if (try_reflect_spell_with_mirror(source->creature.target, ACTOR_ELEMENT_FIRE, source) == 0) {
                s16 random_bonus = (generate_random_value() & 3) + 2;

                duration = (effect->spell_variant >> 2) + random_bonus;
                confusion_threshold = current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL ? CONFUSION_ALWAYS :
                    CONFUSION_SPELL_THRESHOLD;
                try_apply_confusion_status(effect->target, confusion_threshold, duration);
            }
        }
    }
    if (effect->state == LABLIND_WAIT_REMOVE) {
        effect->timer++;
        if (effect->timer >= 0x15) {
            NODE_MARK_REMOVE(effect);
        }
    }
}

/* spell.phase of the spell. */
enum AttachedMotionSpellPhase {
    ATTACHED_MOTION_BEGIN = 0,
    ATTACHED_MOTION_AT_CASTER = 1, /* stay at the caster until it lets the spell go */
    ATTACHED_MOTION_LAUNCH = 2, /* send off the particle */
    ATTACHED_MOTION_FOLLOW = 3, /* follow it; when the ticks are over and no particle was updated, remove */
};

/* Values of AttachedProjectileSpellBody.tracking_state. */
enum LablindTrackingState {
    LABLIND_TRACKING_OFF = 0, /* The spell stops copying the child's position once the child is marked for removal */
    LABLIND_TRACK_CHILD = 0x63, /* Copy the child projectile's position until its node is marked for removal */
};

/* Launch Lablind's confusion projectile from the caster, follow it and wait for both the end time and a tick
 * without particle activity. */
void update_lablind_spell(AttachedProjectileSpellBody *body, ObjectPosition *spell_pos, SpriteFrameState *spell_sprite)
{
    u16 old_timer;
    s16 next_timer;
    SVECTOR delta;
    s32 mode;
    u16 angle;
    SpriteDirectionSteps offsets;
    ActorRecord *caster;
    ObjectNodeHeader *owner_node;
    ObjectPosition *owner_pos;
    ObjectNodeHeader *effect_node;
    ObjectPosition *effect_pos;

    caster = body->spell.caster;
    offsets = interpolation_direction_offsets;
    mode = body->spell.phase;
    owner_node = NODE_HEADER(caster);
    owner_pos = owner_node->position;
    body->frame_count++;

    switch (mode) {
    case ATTACHED_MOTION_BEGIN:
        spell_sprite->color.word = COLOR_NEUTRAL;
        spell_sprite->scale_x = spell_sprite->scale_y = ONE;
        select_record_entry_and_value(spell_sprite, directional_sprite_entries, 0);
        angle = caster->creature.facing;
        moving_particle_effect_updated = LABLIND_PART_ACTIVE;
        body->direction = FACING_DIRECTION(angle);
        body->spell.phase++;
    /* fallthrough */
    case ATTACHED_MOTION_AT_CASTER:
        {
            SpriteFrameState *owner_sprite;

            owner_sprite = owner_node->sprite;

            if ((get_sprite_attachment_vector(owner_sprite->source, owner_sprite, &delta, 0) != 0) ||
                (owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
                spell_pos->x.w.i = owner_pos->x.w.i;
                spell_pos->y.w.i = owner_pos->y.w.i;
                spell_pos->z.w.i = owner_pos->z.w.i;

                if (!(owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
                    spell_pos->x.w.i += delta.vx;
                    spell_pos->y.w.i += delta.vy;
                    spell_pos->z.w.i += delta.vz;
                } else {
                    spell_pos->z.w.i -= 0x40;
                }

                if (body->spell.context[0] & ACTION_SPELL_RELEASED) {
                    body->timer = 0;
                    body->spell.phase++;
                    return;
                }
            }
            return;
        }
    case ATTACHED_MOTION_LAUNCH:
        {

            effect_node = allocate_flagged_object_node(NODE_WITH_SPRITE);

            if (effect_node != 0) {
                SpriteFrameState *emitter_sprite;
                DirectionalParticleChainBody *effect;
                            SpriteFrameState *caster_sprite;

                effect = NODE_BODY(effect_node);

                effect->velocity_x = offsets.entries[body->direction].x << 16;
                effect->velocity_y = offsets.entries[body->direction].y << 16;
                effect->caster = caster;
                effect->target = caster->creature.target;
                effect->chain_index = (body->timer - 1) / 2;
                effect->spell_variant = body->spell.variant;
                effect->direction = body->direction;

                caster_sprite = NODE_HEADER(caster)->sprite;
                body->tile_x =
                    caster_sprite->tile_x + dir_step_x[body->direction];
                body->tile_y =
                    caster_sprite->tile_y + dir_step_y[body->direction];

                if (caster->creature.target != 0) {
                    s32 tile_distance;
                    s32 duration;
                    ObjectPosition *target_pos;
                    u16 end_time;
                    u32 tile_coord;

                    effect->has_target = 1;
                    tile_distance = caster->creature.target_tile_x;
                    tile_coord = caster_sprite->tile_x;
                    if (tile_distance != tile_coord) {
                        tile_distance -= tile_coord;
                    } else {
                        tile_distance = caster->creature.target_tile_y;
                        tile_coord = caster_sprite->tile_y;
                        tile_distance -= tile_coord;
                    }
                    effect->timer = tile_distance < 0 ? -tile_distance * 2 : tile_distance * 2;

                    target_pos = NODE_HEADER(caster->creature.target)->position;
                    duration = effect->timer;
                    if (duration != 0) {
                        effect->velocity_z =
                            (target_pos->z.v - spell_pos->z.v - WORLD_UNITS(32)) /
                            (duration - 1);
                    }
                    end_time = effect->timer;
                    end_time += 0x3C;
                    body->end_time = end_time;
                } else {
                    effect->timer = 0x20;
                    effect->has_target = 0;
                    body->end_time = effect->timer + 0x1E;
                }

                effect_node->update_callback = emit_particles_and_try_confusion;
                effect_pos = effect_node->position;

                effect_pos->x.v = spell_pos->x.v;
                effect_pos->y.v = spell_pos->y.v;
                effect_pos->z.v = spell_pos->z.v;
                emitter_sprite = effect_node->sprite;

                emitter_sprite->color.c.r = emitter_sprite->color.c.g = emitter_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                emitter_sprite->scale_x = emitter_sprite->scale_y = ONE;
                body->child = effect_node;
                body->child_position = effect_pos;
                body->tracking_state = LABLIND_TRACK_CHILD;
            }
            body->spell.phase++;
            return;
        }
    case ATTACHED_MOTION_FOLLOW:
        if (body->tracking_state == LABLIND_TRACK_CHILD) {
            effect_node = body->child;
            effect_pos = body->child_position;

            if (effect_node->flags & NODE_REMOVE) {
                body->tracking_state = LABLIND_TRACKING_OFF;
            } else {
                spell_pos->x.v = effect_pos->x.v;
                spell_pos->y.v = effect_pos->y.v;
                spell_pos->z.v = effect_pos->z.v;
            }
        }
        break;
    default:
        return;
    }

    old_timer = body->timer;
    next_timer = old_timer + 1;

    body->timer = next_timer;
    if (body->end_time < next_timer) {
        s32 effect_updated = moving_particle_effect_updated;

        body->timer = old_timer;
        if (effect_updated == LABLIND_PART_IDLE) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(body);
            return;
        } else {
            moving_particle_effect_updated = LABLIND_PART_IDLE;
        }
    }
}
