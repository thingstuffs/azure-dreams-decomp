#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "dungeon/effect/motion/decrement_effect_counter_by_twelve.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/shade/update_oscillating_fading_effect.h"
#include "dungeon/effect/sprite/draw.h"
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


/* Set by the spell and by its child callbacks while they run; the spell retires once it stays clear. */
#include "dungeon/effect.h"
#include "dungeon/data.h"
#include "shared/actor_property_flags.h"
#include "dungeon/actor/effect.h"
#include "shared/audio_commands.h"

void (*const dungeon_1912800_entry)(TravelingSpellBody *, ObjectPosition *, SpriteFrameState *) =
    update_lesleep_spell;

void update_lesleep_spell(TravelingSpellBody *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    SVECTOR offset;
    GpuRectBuffer rect;
    s16 steps[8][2] = {
        { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, -32 }, { 0, -32 }, { 32, -32 }
    };
    ObjectNodeHeader *caster_node;
    ObjectPosition *caster_position;
    ObjectNodeHeader *node;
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
        spell->direction = FACING_DIRECTION(caster->facing);
        pulsing_bolt_ellipse_parameters.center_color.c.r = 0xE0;
        pulsing_bolt_ellipse_parameters.center_color.c.g = 0xE0;
        pulsing_bolt_ellipse_parameters.center_color.c.b = 0xE0;
        pulsing_bolt_ellipse_parameters.outer_color.c.r = 0;
        pulsing_bolt_ellipse_parameters.outer_color.c.g = 0;
        pulsing_bolt_ellipse_parameters.outer_color.c.b = 0;
        rect.words[0] = RECT_WORD(0x340, 0x140);
        rect.words[1] = RECT_WORD(0x40, 0x40);
        draw_textured_ellipse(&pulsing_bolt_ellipse_parameters, &rect, 1, 0);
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
        if (!(spell->flags & 4)) {
            register_node(NODE_HEADER(spell), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->scale_x = sprite->scale_y = 2000;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spell->flags |= 4;
        }
        if (caster->target) {
            ActorRecord *target = caster->target;
            SpriteFrameState *caster_sprite;

            target_position = NODE_HEADER(target)->position;
            spell->target_height = target_position->z.w.i - (entity_height_offsets[target->species] >> 1);
            caster_sprite = NODE_HEADER(caster)->sprite;
            spell->next_tile_x = caster_sprite->tile_x + dir_step_x[spell->direction];
            spell->next_tile_y = caster_sprite->tile_y + dir_step_y[spell->direction];
            spell->flight_ticks = abs(caster->target_tile_x != caster_sprite->tile_x
                                          ? caster->target_tile_x - caster_sprite->tile_x
                                          : caster->target_tile_y - caster_sprite->tile_y) * 2 - 1;
        } else {
            spell->target_height = caster->ground_height - 80;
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
        for (i = 0; i < 16; i++) {
            /* Each particle starts at the spell's node with the spell's direction, a fixed colour word and a
   random value. */
            create_jittered_countdown_effect(NODE_HEADER(spell), spell->direction, 0xFF4040, (rand() & 63) | 64, 0, 0, 0);
        }
        if (check_adjacent_tile_height_clearance(position->x.w.i, position->y.w.i, position->z.w.i, caster->target)) {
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
        if (++spell->pulse_ticks >= spell->pulse_period) {
            spell->pulse_ticks = 0;
            spell->shrinking ^= 1;
        }
        if (--spell->flight_ticks <= 0) {
            if (caster->target) {
                spell->effect.phase = PULSING_SPELL_IMPACT_DELAY;
                spell->timer = 0;
                caster->target->flags14 |= ACTOR_MOTION_HELD;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                target_position = NODE_HEADER(caster->target)->position;
                position->x.w.i = target_position->x.w.i;
                position->y.w.i = target_position->y.w.i;
                position->z.w.i = target_position->z.w.i - entity_height_offsets[caster->target->species];
                node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (node) {
                    burst = NODE_BODY(node);
                    burst->ticks_left = 120;
                    burst->caster = caster;
                    burst->target = caster->target;
                    burst->spell = spell;
                    node->update_callback = update_oscillating_fading_effect;
                    register_node(node, draw_linked_gap_effects);
                    burst_sprite = node->sprite;
                    burst_sprite->tpage_abr = BLEND_ADD;
                    burst_sprite->depth_bias = 0;
                    burst_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    target_position = NODE_HEADER(caster->target)->position;
                    burst_position = node->position;
                    burst_position->x.v = target_position->x.v;
                    burst_position->y.v = target_position->y.v;
                    burst_position->z.v = target_position->z.v - (20 << 16);
                    burst_position->z.v = -((entity_height_offsets[caster->target->species] >> 1) << 16);
                    if (burst_position->z.v > -(20 << 16)) {
                        burst_position->z.v = -(20 << 16);
                    }
                    burst_position->z.v += target_position->z.v;
                    burst->base_height = target_position->z.v;
                    burst_sprite = node->sprite;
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
            if (!try_trigger_target_record_effect(caster->target, ACTOR_ELEMENT_WATER, caster)) {
                int amount = (spell->effect.variant >> 2) + 2 + (generate_random_value() & 3);
                int chance = 16;


                if (current_spell_effect_variant == 0xFF) {
                    chance = 0xFF;
                }
                try_apply_sleep_effect(caster->target, chance, amount);
            }
            caster->target->flags14 &= ~ACTOR_MOTION_HELD;
        }
        if ((s16)spell->timer >= 120) {
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case PULSING_SPELL_WAIT_BURST:
        if (spell->burst_done) {
            ActorRecord *target = caster->target;

            target->flags14 &= ~ACTOR_MOTION_HELD;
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
                g_dungeon_status.active_actor = 0;
                NODE_MARK_REMOVE(spell);
            } else {
                pulsing_bolt_effect_updated = 0;
            }
        }
        break;
    }
}
