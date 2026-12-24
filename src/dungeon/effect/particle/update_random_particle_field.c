#include "shared/audio_commands.h"
/* Falling particle fields, terrain impacts, nearby attacks, and linked item amount reduction. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle/update_random_particle_field.h"
#include "shared/object_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/object.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"

/* Selector bank entry calls the complete native initialization member. */
void (*const random_particle_field_entry_pointer)(FallingParticleFieldSpellBody *, ObjectPosition *) = update_random_particle_field;
/* Decrements the amounts of flagged entries in the object's two item slots and returns how many changed. */
s32 decrement_flagged_item_parameters(ActorRecord *actor) {
    s32 changed_count;
    DungeonItemEntry *entry;

    changed_count = 0;
    if (has_anchor_linked_object_flag(actor) != 0) {
        return changed_count;
    }
    entry = actor->weapon;
    if (entry != 0) {
        u8 category = entry->kind;
        u8 column = entry->subtype;
        ItemRecord *records = item_category_groups[category].records.full;
        if (((s16)records[column].flags & 0x8000) != 0 &&
            entry->amount >= -0x62) {
            entry->amount--;
            changed_count = 1;
        }
    }
    entry = actor->shield;
    if (entry != 0) {
        u8 category = entry->kind;
        u8 column = entry->subtype;
        ItemRecord *records = item_category_groups[category].records.full;
        if (((s16)records[column].flags & 0x8000) != 0) {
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
    PARTICLE_FIELD_RUN = 1, /* create particles, do the damage to the actors around */
    PARTICLE_FIELD_FINISH = 0xFF, /* wait until no part was updated, then remove */
};

/* Emits a field of falling particles, attacks nearby eligible actors, and reduces their flagged item
   amounts. */
void update_random_particle_field(FallingParticleFieldSpellBody *self, ObjectPosition *position)
{
    ActorRecord *effect;
    ObjectPosition *output_data;
    FallingParticleEffectBody *search_origin;
    ActorRecord *target;
    ObjectNodeHeader *particle;
    s32 rand_quotient;
    s16 state;
    s32 spawn_index;
    s32 origin_component;
    s32 random_value;
    s32 value;
    s32 page_value;

    state = self->spell.phase;
    effect = self->spell.caster;
    output_data = position;
    switch (state) {
    case PARTICLE_FIELD_WAIT_RELEASE:
    {
        if ((*self->spell.context & 0x80) == 0) {
            return;
        }
        *output_data = view_reference_entity;
        self->unk_10 = view_reference_entity.x.w.i;
        self->unk_12 = view_reference_entity.y.w.i;
        page_value = (u16)view_reference_entity.z.w.i;
        self->unk_0C = 0x3C;
        self->spell.phase++;
        self->unk_14 = page_value;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
    }
        /* fallthrough */
    case PARTICLE_FIELD_RUN:
        spawn_index = 0x3C - self->unk_0C;
        if (spawn_index >= 8) {
            spawn_index = 8;
        }
        if (spawn_index >= 0) {
            do {
                particle = allocate_list_node(NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    particle->update_callback = drop_particle_to_terrain_and_spawn_impact;
                    register_node(particle, draw_gradient_line_chain);
                    search_origin = NODE_BODY(particle);

                    rand_quotient = rand();
                    random_value = rand_quotient;
                    origin_component = self->unk_10;
                    rand_quotient = random_value / 512;
                    value = origin_component + ((random_value % 512)) - 0x100;
                    if (value < 0) {
                        value = 0;
                    }
                    search_origin->tail.vx = value;
                    search_origin->pos_x.w.i = value;

                    rand_quotient = rand();
                    random_value = rand_quotient;
                    origin_component = self->unk_12;
                    rand_quotient = random_value / 512;
                    value = origin_component + ((random_value % 512)) - 0x100;
                    if (value < 0) {
                        value = 0;
                    }
                    search_origin->tail.vy = value;
                    search_origin->pos_y.w.i = value;

                    value = self->unk_14 - 0x100;
                    search_origin->tail.vz = value;
                    search_origin->pos_z.w.i = value;
                    search_origin->owner = self;
                }
                spawn_index--;
            } while (spawn_index >= 0);
        }

        if (self->unk_0C == 0x1E) {
            target = primary_actor_record;
            if (target != NULL) {
                ActorRecord *lookup_origin = target;
                while ((target = find_eligible_nearby_entry(reference_tile_object.tile_x, reference_tile_object.tile_y, lookup_origin, target)) != NULL) {
                    if ((target->flags1C & ACTOR_PLAYER_SIDE) == 0) {
                        apply_attack_power_and_element_effects(target, 0x20, self->spell.variant, 0xA,
                                      effect->facing, effect, 2);
                    }
                    decrement_flagged_item_parameters(target);
                }
            }
        }

        self->unk_0C--;
        if (self->unk_0C > 0) {
            return;
        }
        self->unk_0C = 8;
        self->spell.phase = PARTICLE_FIELD_FINISH;
        return;

    case PARTICLE_FIELD_FINISH:
        self->unk_0C--;
        if (self->unk_0C > 0) {
            return;
        }
        value = (s16)self->particle_flags;
        if ((value & 0x8000) != 0) {
            self->particle_flags &= 0x7FFF;
            return;
        }
        g_dungeon_status.active_actor = 0;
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
    s16 final_display_y;
    SpriteFrameState *impact_sprite;
    ObjectNodeHeader *impact_effect;
    FallingParticleImpactBody *impact_body;
    FallingParticleFieldSpellBody *owner;

    owner = effect->owner;
    effect->unk_48--;
    owner->particle_flags |= 0x8000;
    switch (effect->unk_4C) {
    case 0:
        effect->unk_48 = 3;
        effect->unk_28.w.i = -4;
        effect->unk_30.w.i = 0x10;
        effect->unk_4C++;

                        /* fallthrough */
    case 1:
        effect->pos_x.v += effect->unk_28.v;
        ticks_left = effect->unk_48;
        effect->pos_z.v += effect->unk_30.v;
        if (ticks_left > 0) {
            return;
        }
        effect->unk_4C++;
        return;
    case 2:
        effect->pos_x.v += effect->unk_28.v;
        effect->tail.vx += (effect->unk_28.w.i * 3) >> 2;
        effect->tail.vz += (effect->unk_30.w.i * 3) >> 2;
        effect->pos_z.v += effect->unk_30.v;
        surface_height = sample_terrain_surface_height(effect->pos_x.w.i, effect->pos_y.w.i, TERRAIN_FROM_TOP);
        if (surface_height > TERRAIN_NO_FLOOR) {
            if (effect->pos_z.w.i > 0) {
                effect->unk_4C = 0xFF;
                return;
            }
        }
        if (surface_height >= effect->pos_z.w.i) {
            return;
        }
        effect->pos_z.w.i = surface_height;
        impact_effect = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (impact_effect != 0) {
            SpriteSourceEntry *animation;

            impact_effect->update_callback = randomize_color;
            impact_body = NODE_BODY(impact_effect);
            impact_body->owner = effect->owner;
            register_node(impact_effect, project_sprite_chain);
            impact_sprite = impact_effect->sprite;
            impact_effect->position->x.v = effect->pos_x.v;
            impact_effect->position->y.v = effect->pos_y.v;
            impact_effect->position->z.v = effect->pos_z.v;
            impact_sprite->scale_x = impact_sprite->scale_y = 0x500;
            impact_sprite->flags = impact_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);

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
        effect->unk_4C++;
        return;
    case 3:
        effect->tail.vx += (effect->unk_28.w.i * 3) >> 2;
        final_display_y = effect->tail.vz + ((effect->unk_30.w.i * 3) >> 2);
        effect->tail.vz = final_display_y;
        if (effect->pos_z.w.i < final_display_y) {
            effect->tail.vz = effect->pos_z.w.i;
            effect->unk_4C = 0xFF;
        }
        return;
    case 0xFF:
        NODE_MARK_REMOVE(effect);
        return;
    default:
        return;
    }
}
