#include "shared/audio_commands.h"
/* Falling particle fields, terrain impacts, nearby attacks, and linked item amount reduction. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/spell/acid_rain/rainfall_and_rust.h"
#include "shared/object_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/object.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"

/* The module entry: a pointer to the Acid Rain spell update. */
void (*const acid_rain_entry)(FallingParticleFieldSpellBody *, ObjectPosition *) = update_acid_rain_spell;
/* Lowers by one the amount of the actor's metal weapon and metal shield, down to -99, unless the equipment is
 * rustproof; returns how many changed. */
s32 rust_metal_weapon_and_shield(ActorRecord *actor) {
    s32 changed_count;
    DungeonItemEntry *entry;

    changed_count = 0;
    if (is_actor_equipment_rustproof(actor) != 0) {
        return changed_count;
    }
    entry = actor->creature.weapon;
    if (entry != NULL) {
        u8 category = entry->kind;
        u8 column = entry->subtype;
        ItemRecord *records = item_category_groups[category].records.full;
        if (((s16)records[column].flags & ITEM_METAL) != 0 &&
            entry->amount >= -0x62) {
            entry->amount--;
            changed_count = 1;
        }
    }
    entry = actor->creature.shield;
    if (entry != NULL) {
        u8 category = entry->kind;
        u8 column = entry->subtype;
        ItemRecord *records = item_category_groups[category].records.full;
        if (((s16)records[column].flags & ITEM_METAL) != 0) {
            if (entry->amount >= -0x62) {
                entry->amount--;
                changed_count += 1;
            }
        }
    }
    return changed_count;
}
/* spell.phase of the spell with the field of particles. */
enum ParticleFieldSpellPhase {
    PARTICLE_FIELD_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then play the CD cue */
    PARTICLE_FIELD_RUN = 1, /* create particles; with 30 ticks left do the damage to the actors around that are not on the player's side */
    PARTICLE_FIELD_FINISH = 0xFF, /* wait until no part was updated, then remove */
};

/* Drops a field of particles, then attacks enemies in the player's room or beside the player with water; tries to
 * rust metal weapons and shields there, allies' too. */
void update_acid_rain_spell(FallingParticleFieldSpellBody *self, ObjectPosition *position) {
    ActorRecord *caster;
    ObjectPosition *field_position;
    FallingParticleEffectBody *particle_body;
    ActorRecord *target;
    ObjectNodeHeader *particle;
    s32 spawn_roll;
    s16 state;
    s32 spawn_index;
    s32 origin_component;
    s32 random_value;
    s32 spawn_coord;
    s32 particle_flags;
    s32 center_z;

    state = self->spell.phase;
    caster = self->spell.caster;
    field_position = position;
    switch (state) {
    case PARTICLE_FIELD_WAIT_RELEASE:
        if ((*self->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        *field_position = view_reference_entity;
        self->center_x = view_reference_entity.x.w.i;
        self->center_y = view_reference_entity.y.w.i;
        center_z = (u16)view_reference_entity.z.w.i;
        self->phase_ticks_left = 60;
        self->spell.phase++;
        self->center_z = center_z;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        /* fallthrough */
    case PARTICLE_FIELD_RUN:
        spawn_index = 60 - self->phase_ticks_left;
        if (spawn_index >= 8) {
            spawn_index = 8;
        }
        if (spawn_index >= 0) {
            do {
                particle = alloc_list_node(NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    particle->update_callback = drop_particle_to_terrain_and_spawn_impact;
                    register_node(particle, draw_gradient_line_chain);
                    particle_body = NODE_BODY(particle);

                    spawn_roll = rand();
                    random_value = spawn_roll;
                    origin_component = self->center_x;
                    spawn_roll = random_value / 512;
                    spawn_coord = origin_component + ((random_value % 512)) - 0x100;
                    if (spawn_coord < 0) {
                        spawn_coord = 0;
                    }
                    particle_body->tail.vx = spawn_coord;
                    particle_body->pos_x.w.i = spawn_coord;

                    spawn_roll = rand();
                    random_value = spawn_roll;
                    origin_component = self->center_y;
                    spawn_roll = random_value / 512;
                    spawn_coord = origin_component + ((random_value % 512)) - 0x100;
                    if (spawn_coord < 0) {
                        spawn_coord = 0;
                    }
                    particle_body->tail.vy = spawn_coord;
                    particle_body->pos_y.w.i = spawn_coord;

                    spawn_coord = self->center_z - 0x100;
                    particle_body->tail.vz = spawn_coord;
                    particle_body->pos_z.w.i = spawn_coord;
                    particle_body->owner = self;
                }
                spawn_index--;
            } while (spawn_index >= 0);
        }

        if (self->phase_ticks_left == 30) {
            target = primary_actor_record;
            if (target != NULL) {
                ActorRecord *lookup_origin = target;
                while ((target = find_next_actor_in_room_or_adjacent(reference_tile_object.tile_x,
                                                                     reference_tile_object.tile_y, lookup_origin,
                                                                     target)) != NULL) {
                    if ((target->creature.state_flags & ACTOR_PLAYER_SIDE) == 0) {
                        apply_attack_power_and_element_effects(target, 0x20, self->spell.variant,
                                                               ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                                               caster->creature.facing, caster, 2);
                    }
                    rust_metal_weapon_and_shield(target);
                }
            }
        }

        self->phase_ticks_left--;
        if (self->phase_ticks_left > 0) {
            return;
        }
        self->phase_ticks_left = 8;
        self->spell.phase = PARTICLE_FIELD_FINISH;
        return;

    case PARTICLE_FIELD_FINISH:
        self->phase_ticks_left--;
        if (self->phase_ticks_left > 0) {
            return;
        }
        particle_flags = (s16)self->particle_flags;
        if ((particle_flags & SPELL_PART_ALIVE) != 0) {
            self->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(self);

        return;
    default:
        return;
    }
}
/* Moves a particle toward the terrain, spawns a random impact sprite on contact, and retires it afterward. */
void drop_particle_to_terrain_and_spawn_impact(FallingParticleEffectBody *effect) {
    s32 ticks_left;
    s32 surface_height;
    s16 tail_z;
    SpriteFrameState *impact_sprite;
    ObjectNodeHeader *impact_effect;
    FallingParticleImpactBody *impact_body;
    FallingParticleFieldSpellBody *owner;

    owner = effect->owner;
    effect->ticks_left--;
    owner->particle_flags |= SPELL_PART_ALIVE;
    switch (effect->phase) {
    case FALLING_PARTICLE_BEGIN:
        effect->ticks_left = 3;
        effect->velocity_x.w.i = -4;
        effect->velocity_z.w.i = 0x10;
        effect->phase++;

                        /* fallthrough */
    case FALLING_PARTICLE_GROW:
        effect->pos_x.v += effect->velocity_x.v;
        ticks_left = effect->ticks_left;
        effect->pos_z.v += effect->velocity_z.v;
        if (ticks_left > 0) {
            return;
        }
        effect->phase++;
        return;
    case FALLING_PARTICLE_FALL:
        effect->pos_x.v += effect->velocity_x.v;
        effect->tail.vx += (effect->velocity_x.w.i * 3) >> 2;
        effect->tail.vz += (effect->velocity_z.w.i * 3) >> 2;
        effect->pos_z.v += effect->velocity_z.v;
        surface_height = sample_terrain_surface_height(effect->pos_x.w.i, effect->pos_y.w.i, TERRAIN_FROM_TOP);
        if (surface_height > TERRAIN_NO_FLOOR) {
            if (effect->pos_z.w.i > 0) {
                effect->phase = FALLING_PARTICLE_END;
                return;
            }
        }
        if (surface_height >= effect->pos_z.w.i) {
            return;
        }
        effect->pos_z.w.i = surface_height;
        impact_effect = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (impact_effect != NULL) {
            SpriteSourceEntry *animation;

            impact_effect->update_callback = animate_random_color_impact;
            impact_body = NODE_BODY(impact_effect);
            impact_body->owner = effect->owner;
            register_node(impact_effect, project_sprite_chain);
            impact_sprite = impact_effect->sprite;
            impact_effect->position->x.v = effect->pos_x.v;
            impact_effect->position->y.v = effect->pos_y.v;
            impact_effect->position->z.v = effect->pos_z.v;
            impact_sprite->scale_x = impact_sprite->scale_y = 0x500;
            impact_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            if (rand() & 1) {
                animation = &rising_sprite_entries;
            } else {
                animation = &moving_sprite_entries;
            }
            impact_sprite->frame_entry = animation;
            impact_sprite->source = animation->source;
            impact_sprite->frame_index = 0;
            impact_sprite->frame_ticks = 0;
        }
        effect->phase++;
        return;
    case FALLING_PARTICLE_LAND:
        effect->tail.vx += (effect->velocity_x.w.i * 3) >> 2;
        tail_z = effect->tail.vz + ((effect->velocity_z.w.i * 3) >> 2);
        effect->tail.vz = tail_z;
        if (effect->pos_z.w.i < tail_z) {
            effect->tail.vz = effect->pos_z.w.i;
            effect->phase = FALLING_PARTICLE_END;
        }
        return;
    case FALLING_PARTICLE_END:
        NODE_MARK_REMOVE(effect);
        return;
    default:
        return;
    }
}
