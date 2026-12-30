#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "dungeon/spell/lesleep/jittered_trail_particles.h"
#include "dungeon/effect/screen.h"
#include "dungeon/spell/lesleep/update_bobbing_target_bolt_burst.h"
#include "dungeon/spell/lesleep/bolt_and_particle_rendering.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"
#include "engine/graphics.h"
#include "engine/node/registration.h"
#include "sdk/abs.h"
#include "sdk/rand.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/entity_height_offsets.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"

/* pulsing_bolt_effect_updated is set by the spell and its child callbacks while they run; the spell is removed once
 * it stays clear. */
#include "dungeon/effect.h"
#include "dungeon/data.h"
#include "shared/actor_property_flags.h"
#include "dungeon/actor/effect.h"
#include "shared/audio_commands.h"

void (*const lesleep_entry)(TravelingSpellBody *, ObjectPosition *, SpriteFrameState *) =
    update_lesleep_spell;

void update_lesleep_spell(TravelingSpellBody *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    SVECTOR offset;
    GpuRectBuffer rect;
    s16 steps[DIRECTION_COUNT][2] = {
        { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, -32 }, { 0, -32 }, { 32, -32 }
    };
    ObjectNodeHeader *caster_node;
    ObjectPosition *caster_position;
    ObjectNodeHeader *burst_node;
    ObjectPosition *target_position;
    ObjectPosition *burst_position;
    SpriteFrameState *burst_sprite;
    BoltBurst *burst;
    int i;

    caster_node = NODE_HEADER(caster);
    caster_position = caster_node->position;
    switch (spell->effect.phase) {
    case PULSING_SPELL_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        spell->part = pulsing_bolt_spell_part_texture;
        sprite->source = &spell->part;
        spell->direction = FACING_DIRECTION(caster->creature.facing);
        pulsing_bolt_ellipse_parameters.center_color.c.r = 0xE0;
        pulsing_bolt_ellipse_parameters.center_color.c.g = 0xE0;
        pulsing_bolt_ellipse_parameters.center_color.c.b = 0xE0;
        pulsing_bolt_ellipse_parameters.outer_color.c.r = 0;
        pulsing_bolt_ellipse_parameters.outer_color.c.g = 0;
        pulsing_bolt_ellipse_parameters.outer_color.c.b = 0;
        rect.words[0] = RECT_WORD(832, 320);
        rect.words[1] = RECT_WORD(64, 64);
        draw_textured_ellipse(&pulsing_bolt_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        pulsing_bolt_effect_updated = 1;
        spell->effect.phase++;
    /* fallthrough */
    case PULSING_SPELL_AIM:
        if (!get_sprite_attachment_vector(caster_node->sprite->source, caster_node->sprite, &offset, 0) &&
            !(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }
        position->x.w.i = caster_position->x.w.i;
        position->y.w.i = caster_position->y.w.i;
        position->z.w.i = caster_position->z.w.i;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += offset.vx;
            position->y.w.i += offset.vy;
            position->z.w.i += offset.vz;
        } else {
            position->z.w.i -= 64;
        }
        if (!(*spell->effect.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        if (!(spell->flags & PULSING_SPRITE_REGISTERED)) {
            register_node(NODE_HEADER(spell), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->scale_x = sprite->scale_y = 2000;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spell->flags |= PULSING_SPRITE_REGISTERED;
        }
        if (caster->creature.target) {
            ActorRecord *target = caster->creature.target;
            SpriteFrameState *caster_sprite;

            target_position = NODE_HEADER(target)->position;
            spell->target_height = target_position->z.w.i - (entity_height_offsets[target->creature.species] >> 1);
            caster_sprite = NODE_HEADER(caster)->sprite;
            spell->next_tile_x = caster_sprite->tile_x + dir_step_x[spell->direction];
            spell->next_tile_y = caster_sprite->tile_y + dir_step_y[spell->direction];
            spell->flight_ticks = abs(caster->creature.target_tile_x != caster_sprite->tile_x
                                          ? caster->creature.target_tile_x - caster_sprite->tile_x
                                          : caster->creature.target_tile_y - caster_sprite->tile_y) *
                                      2 -
                                  1;
        } else {
            spell->target_height = caster->creature.ground_height - 80;
            spell->flight_ticks = 32;
        }
        position->velocity_x.v = WORLD_UNITS(steps[spell->direction][0]);
        position->velocity_y.v = WORLD_UNITS(steps[spell->direction][1]);
        position->velocity_z.v = (WORLD_UNITS(spell->target_height) - position->z.v) / spell->flight_ticks;
        spell->timer = 0;
        spell->shrinking = PULSE_EXPAND;
        spell->pulse_ticks = 0;
        spell->pulse_half_period = 5;
        spell->pulse_step = 200;
        spell->effect.phase++;
        spell->initial_ticks = spell->flight_ticks;
        spell->ticks_squared = spell->flight_ticks * spell->flight_ticks;
        break;
    case PULSING_SPELL_TRAVEL:
        for (i = 0; i < 16; i++) {
            /* Sixteen particles jittered around the spell, each with its direction, one colour and a random
             * brightness. */
            create_jittered_countdown_effect(NODE_HEADER(spell), spell->direction, 0xFF4040, (rand() & 63) | 64, 0, 0,
                                             0);
        }
        if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i, position->z.w.i,
                                             caster->creature.target)) {
            spell->effect.phase = PULSING_SPELL_END;
            spell->timer = 0;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            break;
        }
        sprite->angle_z += 400;
        if (sprite->angle_z > ANGLE_FULL_TURN) {
            sprite->angle_z -= ANGLE_FULL_TURN;
        }
        if (!spell->shrinking) {
            sprite->scale_x += spell->pulse_step;
            sprite->scale_y += spell->pulse_step;
        } else {
            sprite->scale_x -= spell->pulse_step;
            sprite->scale_y -= spell->pulse_step;
        }
        if (++spell->pulse_ticks >= spell->pulse_half_period) {
            spell->pulse_ticks = 0;
            spell->shrinking ^= PULSE_SHRINK;
        }
        if (--spell->flight_ticks <= 0) {
            if (caster->creature.target) {
                spell->effect.phase = PULSING_SPELL_IMPACT_DELAY;
                spell->timer = 0;
                caster->creature.target->creature.property_flags |= ACTOR_MOTION_HELD;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                target_position = NODE_HEADER(caster->creature.target)->position;
                position->x.w.i = target_position->x.w.i;
                position->y.w.i = target_position->y.w.i;
                position->z.w.i =
                    target_position->z.w.i - entity_height_offsets[caster->creature.target->creature.species];
                burst_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (burst_node) {
                    burst = NODE_BODY(burst_node);
                    burst->ticks_left = 120;
                    burst->caster = caster;
                    burst->target = caster->creature.target;
                    burst->spell = spell;
                    burst_node->update_callback = update_bobbing_target_bolt_burst;
                    register_node(burst_node, draw_linked_bolt_bursts);
                    burst_sprite = burst_node->sprite;
                    burst_sprite->tpage_abr = BLEND_ADD;
                    burst_sprite->depth_bias = 0;
                    burst_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    target_position = NODE_HEADER(caster->creature.target)->position;
                    burst_position = burst_node->position;
                    burst_position->x.v = target_position->x.v;
                    burst_position->y.v = target_position->y.v;
                    burst_position->z.v = target_position->z.v - WORLD_UNITS(20);
                    burst_position->z.v =
                        -WORLD_UNITS(entity_height_offsets[caster->creature.target->creature.species] >> 1);
                    if (burst_position->z.v > -WORLD_UNITS(20)) {
                        burst_position->z.v = -WORLD_UNITS(20);
                    }
                    burst_position->z.v += target_position->z.v;
                    burst->base_height = target_position->z.v;
                    burst_sprite = burst_node->sprite;
                    burst_sprite->color.c.r = burst_sprite->color.c.g = burst_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                    burst_sprite->scale_x = burst_sprite->scale_y = 0;
                    burst->part = pulsing_bolt_burst_part_texture;
                    burst_sprite->source = &burst->part;
                }
            } else {
                spell->effect.phase = PULSING_SPELL_END;
                spell->timer = 0;
            }
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            sprite->scale_x = sprite->scale_y = 0;
            break;
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        break;
    case PULSING_SPELL_IMPACT_DELAY:
        if ((s16)++spell->timer == 4) {
            spell->effect.phase = PULSING_SPELL_APPLY;
            spell->timer = 0;
            spell->burst_done = 0;
        }
        break;
    case PULSING_SPELL_APPLY:
        if ((s16)++spell->timer == 100) {
            if (!try_reflect_spell_with_mirror(caster->creature.target, ACTOR_ELEMENT_WATER, caster)) {
                int sleep_duration = (spell->effect.variant >> 2) + 2 + (generate_random_value() & 3);
                int chance = SLEEP_CHANCE_SPELL;

                if (current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL) {
                    chance = SLEEP_CHANCE_MAGIC_BALL;
                }
                try_apply_sleep_effect(caster->creature.target, chance, sleep_duration);
            }
            caster->creature.target->creature.property_flags &= ~ACTOR_MOTION_HELD;
        }
        if ((s16)spell->timer >= 120) {
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case PULSING_SPELL_WAIT_BURST:
        if (spell->burst_done) {
            ActorRecord *target = caster->creature.target;

            target->creature.property_flags &= ~ACTOR_MOTION_HELD;
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case PULSING_SPELL_DELAY:
        if ((s16)++spell->timer > 10) {
            spell->effect.phase = PULSING_SPELL_END;
            spell->timer = 30;
        }
        break;
    case PULSING_SPELL_END:
        if ((s16)++spell->timer > 30) {
            spell->timer--;
            if (!pulsing_bolt_effect_updated) {
                g_dungeon_status.active_actor = NULL;
                NODE_MARK_REMOVE(spell);
            } else {
                pulsing_bolt_effect_updated = 0;
            }
        }
        break;
    }
}
