/* LoBlind leaves a fading trail, draws particles back to the point of impact and tries to blind the target. */
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "dungeon/effect/particle/actor_particle_images.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/audio_commands.h"
#include "shared/gpu_packets.h"
#include "shared/actor_property_flags.h"
#include "shared/slus_callbacks.h"
#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/returning_particle.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"

void (*const loblind_entry)(struct LoBlindSpell *, ObjectPosition *, SpriteFrameState *) = update_loblind_spell;
const UnalignedDirectionSteps dungeon_18f4800_offsets = { {
    {16, 0}, {16, 16}, {0, 16}, {-16, 16},
    {-16, 0}, {-16, 0xFFF0}, {0, 0xFFF0}, {16, 0xFFF0}
} };

/* Projects linked points and queues visible square particles with color scaled by each point's intensity. */
s32 draw_actor_effect_points(ReturningParticleBody *particle, ObjectPosition *position,
                             SpriteFrameState *unused_sprite) {
    GameWork *game_work = &g_game_work;
    GpuContext *draw_buffer =
        g_game_work.draw_buffer;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    DR_MODE *draw_mode_packet;
    PointPacket *tile_prim;
    u32 tpage;
    ObjectNodeHeader *next_object;
    void *packet_start;
    GpuContext *final_draw_buffer;

    packet_start = draw_buffer->packetCursor;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    do {
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        tile_prim = scratch->packet_cursor;
        scratch->packet_cursor = tile_prim + 1;

        scratch->sort_depth = RotTransPers(&scratch->position, &tile_prim->xy,
                                           &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            tile_prim->color.word = particle->color;

            tile_prim->color.c.r = (tile_prim->color.c.r * particle->intensity) / 0x100;
            tile_prim->color.c.g = (tile_prim->color.c.g * particle->intensity) / 0x100;
            tile_prim->color.c.b = (tile_prim->color.c.b * particle->intensity) / 0x100;

            setlen(tile_prim, GPU_TILE_1_LENGTH);
            tile_prim->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->sort_depth], tile_prim);

            draw_mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode_packet + 1;
            tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode_packet, 0, GPU_DITHER_OFF, tpage & 0xFFFF, NULL);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode_packet);
        }
        next_object = NODE_HEADER(particle)->chain_next;
        if (next_object == NULL) {
            break;
        }

        particle = NODE_BODY(next_object);
        position = next_object->position;
    } while (1);

    final_draw_buffer = game_work->draw_buffer;
    final_draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Advances position and velocity, and removes the particle within 16 X units of its origin or when its intensity runs
 * out. */
void accelerate_particle_toward_source(ReturningParticleBody *motion, ObjectPosition *position) {
    s32 x_gap_or_near;

    position->x.v += motion->velocity_x;
    position->y.v += motion->velocity_y;
    position->z.v += motion->velocity_z;
    motion->velocity_x += motion->acceleration_x;
    motion->velocity_y += motion->acceleration_y;
    motion->velocity_z += motion->acceleration_z;
    x_gap_or_near = abs(motion->origin_x - position->x.w.i);
    x_gap_or_near = x_gap_or_near < 0x10;
    actor_effect_particle_update_flag[0] = 1;
    if (x_gap_or_near) {
        NODE_MARK_REMOVE(motion);
    }

    motion->intensity -= 8;
    if (motion->intensity <= 0) {
        NODE_MARK_REMOVE(motion);
    }
}

/* Creates a particle at an offset from the parent that accelerates back toward it, and lives for at most about an
 * eighth of initial_intensity updates. */
void create_accelerating_return_particle(ObjectNodeHeader *parent, s32 direction, s32 color, s32 initial_intensity,
                                         s32 offset_x, s32 offset_y, s32 offset_z) {
    s16 intensity;
    ReturningParticleBody *point;
    ObjectNodeHeader *effect;

    effect = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != NULL) {
        effect->update_callback = accelerate_particle_toward_source;
        effect->position->x.w.i = parent->position->x.w.i + offset_x;
        effect->position->y.w.i = parent->position->y.w.i + offset_y;
        effect->position->z.w.i = parent->position->z.w.i + offset_z;
        point = NODE_BODY(effect);
        point->origin_x = parent->position->x.w.i;
        point->origin_y = parent->position->y.w.i;
        point->origin_z = parent->position->z.w.i;
        intensity = initial_intensity;
        point->acceleration_x = -(offset_x << 16) / (intensity / 8) / 16;
        point->acceleration_y = -(offset_y << 16) / (intensity / 8) / 16;
        point->acceleration_z = -(offset_z << 16) / (intensity / 8) / 16;
        point->direction = direction;
        point->intensity = intensity;
        register_node(effect, draw_actor_effect_points);
        point->color = color;
    }
}

/* Fades and rotates an effect, decrements its timer, and flags completion. */
void fade_and_rotate_timed_effect(TimedEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 old_angle;
    s16 ticks_left;
    u16 next_angle;

    ticks_left = body->ticks_left;
    actor_effect_particle_update_flag[0] = 1;
    body->ticks_left = ticks_left - 1;

    sprite->color.c.r = (sprite->color.c.r * 0xA) / 13;
    sprite->color.c.g = (sprite->color.c.g * 0xA) / 13;
    sprite->color.c.b = (sprite->color.c.b * 0xA) / 13;

    old_angle = sprite->angle_z;
    next_angle = old_angle + 0x300;
    sprite->angle_z = next_angle;

    if (next_angle > ANGLE_FULL_TURN) {
        sprite->angle_z = old_angle - 0xD00;
    }

    if (body->ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(body);
    }
}

/* spell.phase of the spell that blinds its target. */
enum BlindSpellPhase {
    BLIND_SPELL_BEGIN = 0,
    BLIND_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    BLIND_SPELL_FLY = 2, /* Fly to the target. Without one, finish over a floor gap or when the countdown runs out. */
    BLIND_SPELL_GROW = 3, /* grow for four ticks, then shrink, 81 ticks in all */
    BLIND_SPELL_BLIND = 4, /* turn and draw particles in, then try to blind the target */
    BLIND_SPELL_SHRINK = 5, /* keep turning while it shrinks and dims, for 20 ticks */
    BLIND_SPELL_FINISH = 6, /* wait until no part was updated, then remove */
};

/* LoBlindSpell.draw_flags tracks registration of the LoBlind projectile. */
#define LOBLIND_DRAW_REGISTERED 4 /* Register the subtractive sprite only once after release */

/* Updates the actor effect through movement, particle emission, fading, and cleanup. */
void update_loblind_spell(LoBlindSpell *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR position_delta;
    UnalignedDirectionSteps offsets;
    ActorRecord *caster;
    ObjectNodeHeader *owner;
    ObjectPosition *owner_motion;
    s32 particle_count;
    ObjectPosition *target_position;
    u32 direction_bits;
    ObjectNodeHeader *callback_owner;
    s32 caster_tile;
    SpriteFrameState *caster_sprite;
    s32 distance;
    s16 angle;
    ObjectNodeHeader *trail_node;
    TimedEffectBody *task_body;
    u32 red;
    s32 shade_2;
    s32 offset_x_2;
    s32 offset_y_2;
    s32 offset_z_2;
    OctantStep *steps;
    OctantStep *x_step;
    OctantStep *y_step;

    caster = spell->spell.caster;
    offsets = dungeon_18f4800_offsets;
    owner = NODE_HEADER(caster);
    owner_motion = owner->position;
    spell->finish_timer++;
    switch (spell->spell.phase) {
    case BLIND_SPELL_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        spell->sprite_part = actor_particle_images;
        sprite->source = &spell->sprite_part;
        direction_bits = (u16)caster->creature.facing;
        actor_effect_particle_update_flag[0] = 1;
        spell->direction = FACING_DIRECTION(direction_bits);
        spell->spell.phase++;
    /* fallthrough */
    case BLIND_SPELL_AT_CASTER:
        if (get_sprite_attachment_vector(owner->sprite->source, owner->sprite, &position_delta, 0) == NULL &&
            !(owner->sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        position->x.w.i = owner_motion->x.w.i;
        position->y.w.i = owner_motion->y.w.i;
        position->z.w.i = owner_motion->z.w.i;
        if (!(owner->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += position_delta.vx;
            position->y.w.i += position_delta.vy;
            position->z.w.i += position_delta.vz;
        } else {
            position->z.w.i -= 64;
        }
        if (!(*spell->spell.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        callback_owner = NODE_HEADER(spell);
        if (!(spell->draw_flags & LOBLIND_DRAW_REGISTERED)) {
            register_node(callback_owner, project_sprite_chain);
            sprite->tpage_abr = BLEND_SUBTRACT;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->scale_x = sprite->scale_y = ONE / 2;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spell->draw_flags |= LOBLIND_DRAW_REGISTERED;
        }
        if (caster->creature.target != NULL) {
            target_position = NODE_HEADER(caster->creature.target)->position;
            spell->target_z = target_position->z.w.i - 64;
        } else {
            spell->target_z = caster->creature.ground_height - 80;
        }

        caster_sprite = NODE_HEADER(caster)->sprite;
        spell->next_tile_x = caster_sprite->tile_x + dir_step_x[spell->direction];
        spell->next_tile_y = caster_sprite->tile_y + dir_step_y[spell->direction];
        distance = caster->creature.target_tile_x;
        caster_tile = caster_sprite->tile_x;
        if (distance == caster_tile) {
            distance = caster->creature.target_tile_y;
            caster_tile = caster_sprite->tile_y;
        }
        distance -= caster_tile;
        if (distance < 0) {
            distance = -distance;
        }
        spell->countdown = distance * 4 - 3;
        steps = offsets.entries;
        x_step = &steps[spell->direction];
        position->velocity_x.v = x_step->x << 16;
        y_step = &steps[spell->direction];
        position->velocity_y.v = y_step->y << 16;
        position->velocity_z.v = ((spell->target_z << 16) - position->z.v) / spell->countdown;
        spell->finish_timer = 0;
        spell->spell.phase++;
        return;

    case BLIND_SPELL_FLY:
        if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i,
                                             position->z.w.i, caster->creature.target) != 0) {
            goto state1_cleanup;
        }
        angle = sprite->angle_z;
        sprite->angle_z += 0x300;
        if (angle < -0x300 || angle > 0xD00) {
            sprite->angle_z = angle - 0xD00;
        }
        trail_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (trail_node != NULL) {
            ObjectPosition *task_motion;
            SpriteFrameState *task_render;
            task_body = NODE_BODY(trail_node);
            task_body->ticks_left = 16;
            trail_node->update_callback = fade_and_rotate_timed_effect;
            register_node(trail_node, project_sprite_chain);
            task_render = trail_node->sprite;
            task_render->tpage_abr = BLEND_SUBTRACT;
            task_render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            task_motion = trail_node->position;
            task_motion->x.w.i = position->x.w.i;
            task_motion->y.w.i = position->y.w.i;
            task_motion->z.w.i = position->z.w.i;
            task_render = trail_node->sprite;
            task_render->scale_x = task_render->scale_y = ONE / 2;
            task_render->color.c.r = task_render->color.c.g = task_render->color.c.b = 0x78;
            task_body->image_data = actor_particle_images;
            task_render->source = &task_body->image_data;
        }
        spell->countdown--;
        if (spell->countdown <= 0) {
            if (caster->creature.target != NULL) {
                s32 cue_command;
                cue_command = AUDIO_PLAY_CD_CUE;
                target_position = NODE_HEADER(caster->creature.target)->position;
                position->x.w.i = target_position->x.w.i;
                position->y.w.i = target_position->y.w.i;
                position->z.w.i = spell->target_z;
                sprite->source = actor_effect_impact_sprite_commands;
                sprite->scale_x = sprite->scale_y = ONE / 4;
                sprite->tpage_abr = BLEND_SUBTRACT;
                position->z.v += WORLD_UNITS(8);
                sprite->color.c.r = 0x20;
                sprite->color.c.g = 0x20;
                sprite->color.c.b = 0x20;
                spell->scale_decrement = 600;
                spell->color_step = 2;
                spell->angular_velocity = 400;
                spell->impact_timer = 0;
                spell->spell.phase++;
                sprite->depth_bias = 100;
                play_sound_if_enabled(cue_command);
                return;
            }
state1_cleanup:
            unlink_node(NODE_HEADER(spell));
            spell->spell.phase = BLIND_SPELL_FINISH;
            spell->finish_timer = spell->impact_timer = 0;
            return;
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        return;

    case BLIND_SPELL_GROW:
        spell->impact_timer++;
        if (spell->impact_timer < 5) {
            sprite->scale_y += 3000;
            sprite->scale_x = sprite->scale_y;
        } else if (sprite->scale_x >= 0x1001) {
            if (sprite->scale_x >= 0x2EE1) {
                spell->scale_decrement = 700;
            }
            if (sprite->scale_x >= 0x2711) {
                spell->scale_decrement = 500;
            } else if (sprite->scale_x >= 0x2001) {
                spell->scale_decrement = 200;
            } else if (sprite->scale_x >= 0x1801) {
                spell->scale_decrement = 120;
            } else if (sprite->scale_x >= 0x1001) {
                spell->scale_decrement = 60;
            } else if (sprite->scale_x >= 0x801) {
                spell->scale_decrement = 40;
            }
            sprite->scale_x -= spell->scale_decrement;
            sprite->scale_y -= spell->scale_decrement;
        }
        sprite->angle_z += spell->angular_velocity;
        spell->angular_velocity += 20;
        red = sprite->color.c.r;
        if (red < 120) {
            if (red < 60) {
                spell->color_step = 4;
            } else {
                spell->color_step = 1;
            }
            sprite->color.c.r += spell->color_step;
            sprite->color.c.g += spell->color_step;
            sprite->color.c.b += spell->color_step;
        }
        if (spell->impact_timer >= 81) {
            spell->finish_timer = spell->impact_timer = 0;
            spell->spell.phase++;
        }
        for (particle_count = 0; particle_count < 2; particle_count++) {
            shade_2 = (rand() & 0xFF) | 0x80;
            offset_x_2 = (s16)((rand() & 0x7F) - 0x40);
            offset_y_2 = (s16)((rand() & 0x7F) - 0x40);
            offset_z_2 = (s16)((rand() & 0x7F) - 0x40);
            create_accelerating_return_particle(NODE_HEADER(spell), spell->direction, COLOR_BRIGHT_GRAY,
                                                shade_2, offset_x_2, offset_y_2, offset_z_2);
        }
        return;

    case BLIND_SPELL_BLIND:
        for (particle_count = 0; particle_count < 2; particle_count++) {
            s32 shade;
            s32 offset_x;
            s32 offset_y;
            s32 offset_z;
            shade = (rand() & 0xFF) | 0x80;
            offset_x = (s16)((rand() & 0x7F) - 0x40);
            offset_y = (s16)((rand() & 0x7F) - 0x40);
            offset_z = (s16)((rand() & 0x7F) - 0x40);
            create_accelerating_return_particle(NODE_HEADER(spell), spell->direction, COLOR_BRIGHT_GRAY,
                                                shade, offset_x, offset_y, offset_z);
        }

        sprite->angle_z += spell->angular_velocity;
        spell->impact_timer += 2;
        if (spell->impact_timer >= 61) {
            s32 duration;
            s32 chance;
            spell->impact_timer = 40;
            spell->spell.phase++;
            if (try_reflect_spell_with_mirror(caster->creature.target, ACTOR_ELEMENT_WIND, caster) == 0) {
                s32 random_bonus;
                random_bonus = (generate_random_value() & 3) + 4;
                duration = (spell->spell.variant >> 2) + random_bonus;
                chance = (current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL) ? 0xFF : 0x10;
                try_apply_blind_effect(caster->creature.target, chance, duration);
                return;
            }
        }
        return;

    case BLIND_SPELL_SHRINK:
        if (sprite->scale_x >= 51) {
            sprite->scale_x -= spell->scale_decrement * 2;
            sprite->scale_y -= spell->scale_decrement * 2;
        }
        sprite->angle_z += spell->angular_velocity;
        if (sprite->color.c.r >= 7) {
            sprite->color.c.r -= 4;
            sprite->color.c.g -= 4;
            sprite->color.c.b -= 4;
        }
        spell->impact_timer -= 2;
        if (spell->impact_timer <= 0) {
            spell->finish_timer = spell->impact_timer = 0;
            spell->spell.phase++;
            return;
        }
        return;

    case BLIND_SPELL_FINISH: {
        s32 old_timer;
        old_timer = spell->finish_timer;
        spell->finish_timer = old_timer + 1;
        if ((s16)(old_timer + 1) >= 21) {
            s32 child_updated;
            child_updated = actor_effect_particle_update_flag[0];
            spell->finish_timer = old_timer;
            if (child_updated == 0) {
                g_dungeon_status.active_actor = NULL;
                NODE_MARK_REMOVE(spell);
                return;
            }
            actor_effect_particle_update_flag[0] = 0;
        }
    }
    }
}
