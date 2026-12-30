#include "slus.h"
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/system.h"
#include "dungeon/effect/particle.h"
#include "engine/graphics.h"
#include "dungeon/spell/breath/update_breath_spell.h"


#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/effect/motion.h"
#include "shared/direction.h"

/* AttachedParticleChainSpellBody.lead_marker controls whether Breath follows the first particle. */
enum BreathLeadMarker {
    BREATH_NO_LEAD = 0, /* Stop copying the lead particle’s position */
    BREATH_TRACK_LEAD = 0x63, /* Copy the first particle’s position until it is removed */
};

/* spell.phase of the spell. */
enum ParticleChainSpellPhase {
    PARTICLE_CHAIN_BEGIN = 0,
    PARTICLE_CHAIN_AT_CASTER = 1, /* stay at the caster until it lets the spell go */
    PARTICLE_CHAIN_LAUNCH = 2, /* send off a particle in every second tick */
    PARTICLE_CHAIN_FOLLOW = 3, /* follow the first one; past the end time, remove once no particle reports */
};

#define FOLLOW_BREATH_PARTICLE(chain, dest, node, lead) { \
    if ((chain)->lead_marker == BREATH_TRACK_LEAD) { \
        (node) = (chain)->lead_node; \
        (lead) = (chain)->lead_position; \
        if ((node)->flags & NODE_REMOVE) { \
            (chain)->lead_marker = BREATH_NO_LEAD; \
        } else { \
            (dest)->x.v = (lead)->x.v; \
            (dest)->y.v = (lead)->y.v; \
            (dest)->z.v = (lead)->z.v; \
        } \
    } \
}

/* Launch six Breath particles on alternate ticks from the caster's release point. Follow the first and wait for
 * particle activity to stop after the end time. */
void update_breath_spell(AttachedParticleChainSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR offset;
    SpriteDirectionSteps direction_steps;
    s32 state;
    u16 angle;
    ObjectPosition *spawn_position;
    ObjectNodeHeader *node;
    SpriteFrameState *parent_sprite;
    ActorRecord *parent;
    ObjectNodeHeader *parent_node;
    ObjectPosition *parent_position;
    SpriteFrameState *spawn_sprite;
    u16 old_counter;
    s16 new_counter;

    parent = effect->spell.caster;
    direction_steps = attached_particle_direction_steps;
    state = effect->spell.phase;
    parent_node = NODE_HEADER(parent);
    parent_position = parent_node->position;
    effect->frame_count++;
    switch (state) {
    case PARTICLE_CHAIN_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        select_record_entry_and_value(sprite, directional_sprite_entries, 0);
        angle = parent->creature.facing;
        particle_effect_active = PARTICLE_ACTIVITY_SEEN;
        effect->direction = FACING_DIRECTION(angle);
        effect->spell.phase++;

    /* fallthrough */
    case PARTICLE_CHAIN_AT_CASTER:
        {
            parent_sprite = parent_node->sprite;
            if ((get_sprite_attachment_vector(parent_sprite->source, parent_sprite, &offset, 0) != 0)
                || (parent_node->sprite->flags & SPRITE_OFFSCREEN)) {
                position->x.w.i = parent_position->x.w.i;
                position->y.w.i = parent_position->y.w.i;
                position->z.w.i = parent_position->z.w.i;
                if (!(parent_node->sprite->flags & SPRITE_OFFSCREEN)) {
                    position->x.w.i += offset.vx;
                    position->y.w.i += offset.vy;
                    position->z.w.i += offset.vz;
                } else {
                    position->z.w.i -= 0x40;
                }

                effect->spawn_x = position->x.v;
                effect->spawn_y = position->y.v;
                effect->spawn_z = position->z.v;
                if (*effect->spell.context & ACTION_SPELL_RELEASED) {
                    effect->phase_timer = 0;
                    effect->spell.phase++;
                    play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                }
            }
            return;
        }

    case PARTICLE_CHAIN_LAUNCH:
        effect->phase_timer++;
        if (effect->phase_timer & 1) {

            node = allocate_flagged_object_node(NODE_WITH_SPRITE);
            if (node != NULL) {
                DirectionalParticleChainBody *body;
                SpriteFrameState *caster_sprite;

                body = NODE_BODY(node);

                body->velocity_x = WORLD_UNITS(direction_steps.entries[effect->direction].x);
                body->velocity_y = WORLD_UNITS(direction_steps.entries[effect->direction].y);
                body->caster = parent;
                body->target = parent->creature.target;
                body->chain_index =
                    (effect->phase_timer - 1) / 2;
                body->spell_variant = effect->spell.variant;
                body->direction = effect->direction;

                caster_sprite = NODE_HEADER(parent)->sprite;
                effect->front_tile_x = caster_sprite->tile_x + dir_step_x[effect->direction];
                effect->front_tile_y = caster_sprite->tile_y + dir_step_y[effect->direction];

                if (parent->creature.target != NULL) {
                    s32 tile_distance;
                    ObjectPosition *target_pos;
                    s32 z_step;

                    body->has_target = 1;
                    if (parent->creature.target_tile_x != caster_sprite->tile_x) {
                        tile_distance = __builtin_abs(parent->creature.target_tile_x - caster_sprite->tile_x);
                        body->timer = tile_distance * 2;
                    } else {
                        tile_distance = __builtin_abs(parent->creature.target_tile_y - caster_sprite->tile_y);
                        body->timer = tile_distance * 2;
                    }

                    target_pos = NODE_HEADER(parent->creature.target)->position;
                    if (effect->phase_timer == 1) {
                        s32 duration;

                        duration = body->timer;
                        if (duration != 0) {
                            z_step = (target_pos->z.v - position->z.v - WORLD_UNITS(32)) / (duration - 1);
                            body->velocity_z = z_step;
                            position->velocity_z.v = z_step;
                        }
                    } else {
                        body->velocity_z = position->velocity_z.v;
                    }
                } else {
                    body->timer = 8;
                    body->has_target = 0;
                }
                if (effect->phase_timer == 9) {
                    if (parent->creature.target != NULL) {
                        u16 end_time;

                        end_time = body->timer;
                        end_time += 0x28;
                        effect->end_time = end_time;
                    } else {
                        effect->end_time = 0x1E;
                    }
                }
                spawn_position = node->position;
                node->update_callback = &func_800246DC;
                spawn_position->x.v = effect->spawn_x;
                spawn_position->y.v = effect->spawn_y;
                spawn_position->z.v = effect->spawn_z;
                spawn_sprite = node->sprite;
                spawn_sprite->color.c.r = spawn_sprite->color.c.g = spawn_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                spawn_sprite->scale_x = spawn_sprite->scale_y = ONE;
                if (effect->phase_timer == 1) {
                    effect->lead_node = node;
                    effect->lead_position = spawn_position;
                    effect->lead_marker = BREATH_TRACK_LEAD;
                }
            }
        }
        FOLLOW_BREATH_PARTICLE(effect, position, node, spawn_position);
        if (effect->phase_timer >= 0xB) {

            effect->phase_timer = 0; effect->spell.phase++;
        }
        return;

    case PARTICLE_CHAIN_FOLLOW:
        FOLLOW_BREATH_PARTICLE(effect, position, node, spawn_position);
        old_counter = effect->phase_timer;
        new_counter = old_counter + 1;

        effect->phase_timer = new_counter;
        if (effect->end_time < new_counter) {
            s32 effect_active = particle_effect_active;

            effect->phase_timer = old_counter;
            if (effect_active == PARTICLE_ACTIVITY_IDLE) {
                g_dungeon_status.active_actor = 0;
                NODE_MARK_REMOVE(effect);
            } else {
                particle_effect_active = PARTICLE_ACTIVITY_IDLE;
            }
        }

    }
}

