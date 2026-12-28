#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"
#include "dungeon/effect/rectangle_effect_updated_data.h"
#include "dungeon/effect/screen.h"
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



/* The ellipse parameter block is local to the selector 37 bank. */
#include "dungeon/effect.h"
#include "dungeon/data.h"
#include "dungeon/actor/effect.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"

void update_lasleep_spell(PulsingOrbSpell *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    SVECTOR offset;
    GpuRectBuffer rect;
    s16 steps[8][2] = {
        { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, -32 }, { 0, -32 }, { 32, -32 }
    };
    ObjectNodeHeader *caster_node;
    ObjectPosition *caster_position;
    ObjectNodeHeader *ramp_node;
    ObjectNodeHeader *node;
    ObjectPosition *target_position;
    ObjectPosition *child_position;
    SpriteFrameState *child_sprite;
    OrbChildEffect *child;
    int i;

    caster_node = NODE_HEADER(caster);
    caster_position = caster_node->position;
    switch (spell->effect.phase) {
    case PULSING_SPELL_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        spell->part = pulsing_orb_sprite_part;
        sprite->source = &spell->part;
        spell->direction = FACING_DIRECTION(caster->creature.facing);
        pulsing_orb_ellipse_parameters.center_color.c.r = COLOR_NEUTRAL_LEVEL;
        pulsing_orb_ellipse_parameters.center_color.c.g = COLOR_NEUTRAL_LEVEL;
        pulsing_orb_ellipse_parameters.center_color.c.b = COLOR_NEUTRAL_LEVEL;
        pulsing_orb_ellipse_parameters.outer_color.c.r = 4;
        pulsing_orb_ellipse_parameters.outer_color.c.g = 4;
        pulsing_orb_ellipse_parameters.outer_color.c.b = 4;
        rect.words[0] = RECT_WORD(0x340, 0x140);
        rect.words[1] = RECT_WORD(0x40, 0x40);
        draw_textured_ellipse(&pulsing_orb_ellipse_parameters, &rect, 1, 0);
        pulsing_orb_part_updated = 1;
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
        if (!(spell->flags & 4)) {
            register_node(NODE_HEADER(spell), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->scale_x = sprite->scale_y = 2000;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spell->flags |= 4;
        }
        if (caster->creature.target) {
            SpriteFrameState *caster_sprite;

            target_position = NODE_HEADER(caster->creature.target)->position;
            spell->target_height = target_position->z.w.i - (entity_height_offsets[caster->creature.target->creature.species] + 64);
            caster_sprite = NODE_HEADER(caster)->sprite;
            spell->next_tile_x = caster_sprite->tile_x + dir_step_x[spell->direction];
            spell->next_tile_y = caster_sprite->tile_y + dir_step_y[spell->direction];
            spell->flight_ticks = abs(caster->creature.target_tile_x != caster_sprite->tile_x
                                          ? caster->creature.target_tile_x - caster_sprite->tile_x
                                          : caster->creature.target_tile_y - caster_sprite->tile_y) * 2 - 1;
        } else {
            spell->target_height = caster->creature.ground_height - 80;
            spell->flight_ticks = 32;
        }
        position->velocity_x.v = steps[spell->direction][0] << 16;
        position->velocity_y.v = steps[spell->direction][1] << 16;
        position->velocity_z.v = ((spell->target_height << 16) - position->z.v) / spell->flight_ticks;
        spell->timer = 0;
        spell->shrinking = 0;
        spell->pulse_ticks = 0;
        spell->pulse_period = 5;
        spell->pulse_step = 200;
        spell->effect.phase++;
        spell->initial_ticks = spell->flight_ticks;
        spell->ticks_squared = spell->flight_ticks * spell->flight_ticks;
        break;
    case PULSING_SPELL_TRAVEL:
        for (i = 0; i < 4; i++) {
            spawn_linked_effect_particle(NODE_HEADER(spell), spell->direction, 0xE02020, (rand() & 0xFF) | 0x80, 0, 0, 0);
        }
        if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i, position->z.w.i, caster->creature.target)) {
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
        /* BYTES: without the loop that runs once, the saved values end up in other registers and do not match. */
        do {
            if (++spell->pulse_ticks >= spell->pulse_period) {
                spell->pulse_ticks = 0;
                spell->shrinking ^= 1;
            }
        } while (0);
        if (--spell->flight_ticks <= 0) {
            if (caster->creature.target) {
                spell->effect.phase = PULSING_SPELL_IMPACT_DELAY;
                spell->timer = 0;
                target_position = NODE_HEADER(caster->creature.target)->position;
                position->x.w.i = target_position->x.w.i;
                position->y.w.i = target_position->y.w.i;
                position->z.w.i = spell->target_height;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            } else {
                spell->effect.phase = PULSING_SPELL_END;
                spell->timer = 0;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            }
            break;
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        break;
    case PULSING_SPELL_IMPACT_DELAY:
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
        /* BYTES: runs once; see PULSING_SPELL_TRAVEL. */
        do {
            if (++spell->pulse_ticks >= spell->pulse_period) {
                spell->pulse_ticks = 0;
                spell->shrinking ^= 1;
            }
        } while (0);
        if (++spell->timer == 4) {
            ramp_node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            child = NODE_BODY(ramp_node);
            if (ramp_node) {
                child->ticks = 120;
                for (i = 0; i < 60; i++) {
                    child->row_amplitudes[i] = 0;
                }
                child->row_phase_step = 200;
                ramp_node->update_callback = update_timed_value_ramp_effect;
                register_node(ramp_node, project_sprite_chain);
                child_sprite = ramp_node->sprite;
                child_sprite->flags &= ~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                child_sprite->tpage_abr = BLEND_ADD;
                child_sprite->depth_bias = 0;
                child_sprite->flags |= SPRITE_HIDDEN;
                child_position = ramp_node->position;
                child->interval = 0;
                child->row_count = 0;
                target_position = NODE_HEADER(caster->creature.target)->position;
                child_position->x.v = target_position->x.v;
                child_position->y.v = target_position->y.v;
                child_position->z.v = target_position->z.v;
                child_sprite = ramp_node->sprite;
                child_sprite->scale_x = child_sprite->scale_y = ONE;
                child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                for (i = 0; i < 1; i++) {
                    child->parts[i] = pulsing_orb_fade_part_textures[i];
                }
                child_sprite->source = child->parts;
            }
            node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            child = NODE_BODY(node);
            if (node) {
                child->caster = caster;
                child->target = caster->creature.target;
                child->spell = spell;
                child->ramp = NODE_BODY(ramp_node);
                node->update_callback = update_timed_rectangle_effect;
                register_node(node, project_sprite_chain);
                child_sprite = node->sprite;
                child_sprite->tpage_abr = BLEND_ADD;
                child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                child_sprite->depth_bias = 6;
                child_sprite->flags |= SPRITE_HIDDEN;
                child_position = node->position;
                child->interval = 0;
                child->row_count = 0;
                target_position = NODE_HEADER(caster->creature.target)->position;
                child_position->x.v = target_position->x.v;
                child_position->y.v = target_position->y.v;
                child_position->z.v = target_position->z.v - (entity_height_offsets[caster->creature.target->creature.species] >> 1);
                child_sprite = node->sprite;
                child_sprite->scale_x = child_sprite->scale_y = ONE * 5 / 4;
                child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                child->parts[0] = pulsing_orb_rectangle_part_texture;
                child_sprite->source = child->parts;
            }
            if (spell->timer == 4) {
                spell->effect.phase = PULSING_SPELL_APPLY;
                spell->timer = 0;
                spell->flash_done = 0;
            }
        }
        break;
    case PULSING_SPELL_APPLY:
        spell->timer++;
        for (i = 0; i < 5; i++) {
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
        /* BYTES: runs once; see PULSING_SPELL_TRAVEL. */
        do {
            if (++spell->pulse_ticks >= spell->pulse_period) {
                spell->pulse_ticks = 0;
                spell->shrinking ^= 1;
            }
        } while (0);
        if (spell->timer > 10 && spell->timer < 28) {
            sprite->color.c.r = ((30 - spell->timer) << 7) / 20;
            sprite->color.c.g = ((30 - spell->timer) << 7) / 20;
            sprite->color.c.b = ((30 - spell->timer) << 7) / 20;
        }
        if (spell->timer >= 40) {
            sprite->flags |= SPRITE_HIDDEN;
        }
        if (!(spell->timer & 3) && spell->timer < 80) {
            node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            child = NODE_BODY(node);
            if (node) {
                child->ticks = 20;
                child->interval = 10;
                child->age = 0;
                node->update_callback = update_grayscale_fade_effect;
                register_node(node, project_sprite_chain);
                child_sprite = node->sprite;
                child_sprite->tpage_abr = BLEND_ADD;
                child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                target_position = NODE_HEADER(caster->creature.target)->position;
                child_position = node->position;
                child_position->x.v = target_position->x.v + ((((rand() & 31) + 16) * random_sign()) << 16);
                child_position->y.v = target_position->y.v + ((((rand() & 31) + 16) * random_sign()) << 16);
                child_position->z.v = target_position->z.v - (entity_height_offsets[caster->creature.target->creature.species] << 15) -
                                      ((rand() & 31) << 16);
                child_sprite = node->sprite;
                child_sprite->scale_x = child_sprite->scale_y = ONE / 2;
                child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = 0;
                child->parts[0] = pulsing_orb_fade_part_textures[0];
                child_sprite->source = child->parts;
            }
        }
        if (spell->timer == 80 && !try_reflect_spell_with_mirror(caster->creature.target, ACTOR_ELEMENT_FIRE, caster)) {
            int amount = (spell->effect.variant >> 2) + 2 + (generate_random_value() & 3);
            int chance = 16;

            if (current_spell_effect_variant == 0xFF) {
                chance = 0xFF;
            }
            try_apply_sleep_effect(caster->creature.target, chance, amount);
        }
        if (spell->timer >= 120) {
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case PULSING_SPELL_WAIT_BURST:
        if (spell->flash_done) {
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case PULSING_SPELL_DELAY:
        if (++spell->timer > 10) {
            spell->effect.phase = PULSING_SPELL_END;
            spell->timer = 30;
        }
        break;
    case PULSING_SPELL_END:
        if (++spell->timer > 30) {
            spell->timer--;
            if (!pulsing_orb_part_updated) {
                g_dungeon_status.active_actor = 0;
                NODE_MARK_REMOVE(spell);
            } else {
                pulsing_orb_part_updated = 0;
            }
        }
        break;
    }
}
