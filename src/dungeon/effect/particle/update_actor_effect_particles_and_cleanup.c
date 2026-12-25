#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "slus/imports.h"
/* Shaded particle drawing, accelerating return particles, and staged actor effect cleanup. */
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

void (*const dungeon_18f4800_entry)(struct Actor33 *, ObjectPosition *, SpriteFrameState *) = update_actor_effect_particles_and_cleanup;
const UnalignedDirectionSteps dungeon_18f4800_offsets = { {
    {16, 0}, {16, 16}, {0, 16}, {-16, 16},
    {-16, 0}, {-16, 0xFFF0}, {0, 0xFFF0}, {16, 0xFFF0}
} };

/* Queue a shaded tile and draw mode packet, then continue the object chain. */

/* Projects linked points and queues visible square particles with color scaled by each point's intensity. */
s32 draw_actor_effect_points(ReturningParticleBody *particle, ObjectPosition *position)
{
    GameWork *state_slot = &g_game_work;
    GpuContext *state =
        g_game_work.draw_buffer;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    DR_MODE *prim;
    PointPacket *tile_prim;
    u32 draw_mode;
    ObjectNodeHeader *next_object;
    void *packet_start;
    GpuContext *final_state;

    packet_start = state->packetCursor;
    scratch->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    do {
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        tile_prim = scratch->packet_cursor;
        scratch->packet_cursor = tile_prim + 1;

        scratch->sort_depth = RotTransPers(&scratch->position, &tile_prim->data,
            &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < 0x1E0U) {
            *(u32 *)&tile_prim->r = particle->color; /* BYTES: Channel stores change brightness scaling. */

            tile_prim->r = (tile_prim->r * particle->intensity) / 0x100;
            tile_prim->g = (tile_prim->g * particle->intensity) / 0x100;
            tile_prim->b = (tile_prim->b * particle->intensity) / 0x100;

            setlen(tile_prim, 2);
            tile_prim->code = 0x6A;

            addPrim(&scratch->ordering_table[scratch->sort_depth], tile_prim);

            prim = scratch->packet_cursor;
            scratch->packet_cursor = prim + 1;
            draw_mode = GetTPage(0, 1, 0, 0);
            SetDrawMode(prim, 0, 0, draw_mode & 0xFFFF, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], prim);
        }
        next_object = NODE_HEADER(particle)->chain_next;
        if (next_object == 0) {
            break;
        }

        particle = NODE_BODY(next_object);
        position = next_object->position;
    } while (1);

    final_state = state_slot->draw_buffer;
    final_state->packetCursor = scratch->packet_cursor;
    return 0;
}


/* Advance position and velocity, and flag completion near the target or when the countdown expires. */
void accelerate_particle_toward_source(ReturningParticleBody *motion, ObjectPosition *position)
{
    s32 updated_value;

    position->x.v += motion->velocity_x;
    position->y.v += motion->velocity_y;
    position->z.v += motion->velocity_z;
    motion->velocity_x += motion->acceleration_x;
    motion->velocity_y += motion->acceleration_y;
    motion->velocity_z += motion->acceleration_z;
    updated_value = abs(motion->origin_x - position->x.w.i);
    updated_value = updated_value < 0x10;
    actor_effect_particle_update_flag[0] = 1;
    if (updated_value) {
        NODE_MARK_REMOVE(motion);
    }

    motion->intensity -= 8;
    if (motion->intensity <= 0) {
        NODE_MARK_REMOVE(motion);
    }
}

   /* The return particle derives its starting point from the source node's position. */

/* Creates an offset effect with velocity directed back toward the source position. */
void create_accelerating_return_particle(ObjectNodeHeader *parent, s32 setting_14, s32 setting_08, s32 duration, s32 offset_x, s32 offset_y, s32 offset_z) {
    s32 signed_duration;
    s32 step_count;
    s32 delta_x;
    s32 velocity;
    ReturningParticleBody *state;
    ObjectNodeHeader *effect;

    effect = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != NULL) {
        effect->update_callback = accelerate_particle_toward_source;
        effect->position->x.w.i = parent->position->x.w.i + offset_x;
        effect->position->y.w.i = parent->position->y.w.i + offset_y;
        effect->position->z.w.i = parent->position->z.w.i + offset_z;
        state = NODE_BODY(effect);
        state->origin_x = parent->position->x.w.i;
        state->origin_y = parent->position->y.w.i;
        state->origin_z = parent->position->z.w.i;
        signed_duration = (s16) duration;
        delta_x = -(offset_x << 16);
        step_count = signed_duration / 8;
        velocity = delta_x / step_count;
        if (velocity < 0) {
            velocity += 0xF;
            state->acceleration_x = velocity >> 4;
        } else {
            state->acceleration_x = velocity >> 4;
        }
        velocity = -(offset_y << 16) / step_count;
        if (velocity < 0) {
            velocity += 0xF;
            state->acceleration_y = velocity >> 4;
        } else {
            state->acceleration_y = velocity >> 4;
        }
        state->acceleration_z = -(offset_z << 16) / step_count / 16;
        state->direction = setting_14;
        state->intensity = duration;
        register_node(effect, draw_actor_effect_points, signed_duration);
        state->color = setting_08;
    }
}

/* Fades and rotates an effect, decrements its timer, and flags completion. */
void fade_and_rotate_timed_effect(TimedEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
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
    BLIND_SPELL_BEGIN = 0, /* set up */
    BLIND_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    BLIND_SPELL_FLY = 2, /* fly to the target; at a wall or without a target go to the end */
    BLIND_SPELL_GROW = 3, /* grow for four ticks, then shrink, 81 ticks in all */
    BLIND_SPELL_BLIND = 4, /* turn and draw particles in, then set the status */
    BLIND_SPELL_TURN_ON = 5, /* shrink and turn on for 20 ticks */
    BLIND_SPELL_FINISH = 6, /* wait until no part was updated, then remove */
};

/* Updates the actor effect through movement, particle emission, fading, and cleanup. */
void update_actor_effect_particles_and_cleanup(Actor33 *actor, ObjectPosition *motion, SpriteFrameState *sprite)
{
    SVECTOR position_delta;
    UnalignedDirectionSteps offsets;
    ActorRecord *entity;
    ObjectNodeHeader *owner;
    ObjectPosition *owner_motion;
    s32 state;
    s32 particle_count;
    u16 timer;
    ObjectPosition *linked_pos;
    u32 direction_bits;
    ObjectNodeHeader *callback_owner;
    s32 aux_coord;
    SpriteFrameState *aux;
    s32 distance;
    s16 angle;
    ObjectNodeHeader *task;
    TimedEffectBody *task_body;
    u32 color_2;
    s32 more_particles;
    s32 shade_2;
    s32 offset_x_2;
    s32 offset_y_2;
    s32 offset_z_2;

    entity = actor->spell.caster;
    offsets = dungeon_18f4800_offsets;
    timer = actor->timer82;
    state = actor->spell.phase;
    owner = NODE_HEADER(entity);
    owner_motion = owner->position;
    timer++;
    actor->timer82 = timer;
    switch (state) {
    case BLIND_SPELL_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        actor->image_data = actor_particle_images;
        sprite->source = &actor->image_data;
        direction_bits = (u16)entity->facing;
        actor_effect_particle_update_flag[0] = 1;
        actor->direction = FACING_DIRECTION(direction_bits);
        actor->spell.phase++;
    /* fallthrough */
    case BLIND_SPELL_AT_CASTER:
        if (get_sprite_attachment_vector(owner->sprite->source, owner->sprite, &position_delta, 0) == 0 &&
            !(owner->sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion->x.w.i = owner_motion->x.w.i;
        motion->y.w.i = owner_motion->y.w.i;
        motion->z.w.i = owner_motion->z.w.i;
        if (!(owner->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += position_delta.vx;
            motion->y.w.i += position_delta.vy;
            motion->z.w.i += position_delta.vz;
        } else {
            motion->z.w.i -= 0x40;
        }
        if (!(*actor->spell.context & 0x80)) {
            return;
        }
        callback_owner = NODE_HEADER(actor);
        if (!(actor->flags7A & 4)) {
            register_node(callback_owner, project_sprite_chain);
            sprite->tpage_abr = BLEND_SUBTRACT;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->scale_x = sprite->scale_y = ONE / 2;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            actor->flags7A |= 4;
        }
        if (entity->target != 0) {
            linked_pos = NODE_HEADER(entity->target)->position;
            actor->target_y = linked_pos->z.w.i - 0x40;
        } else {
            actor->target_y = entity->ground_height - 0x50;
        }

        aux = NODE_HEADER(entity)->sprite;
        actor->target_x = aux->tile_x + dir_step_x[actor->direction];
        actor->target_z = aux->tile_y + dir_step_y[actor->direction];
        distance = entity->target_tile_x;
        aux_coord = aux->tile_x;
        if (distance == aux_coord) {
            distance = entity->target_tile_y;
            aux_coord = aux->tile_y;
        }
        distance -= aux_coord;
        if (distance < 0) {
            distance = -distance;
        }
        actor->countdown = distance * 4 - 3;
        {
            OctantStep *offset_base = offsets.entries;
            {
                OctantStep *offset = &offset_base[actor->direction];
                motion->velocity_x.v = offset->x << 16;
            }
            {
                OctantStep *offset = &offset_base[actor->direction];
                motion->velocity_y.v = offset->y << 16;
            }
        }
        motion->velocity_z.v = ((actor->target_y << 16) - motion->z.v) / actor->countdown;
        actor->timer82 = 0;
        actor->spell.phase++;
        return;

    case BLIND_SPELL_FLY:
        if (check_adjacent_tile_height_clearance(motion->x.w.i, motion->y.w.i,
                           motion->z.w.i, entity->target) != 0) {
            goto state1_cleanup;
        }
        angle = sprite->angle_z; sprite->angle_z += 0x300;
        if (angle < -0x300 || angle > 0xD00) {
            sprite->angle_z = angle - 0xD00;
        }
        task = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (task != 0) {
            ObjectPosition *task_motion;
            SpriteFrameState *task_render;
            task_body = NODE_BODY(task);
            task_body->ticks_left = 0x10;
            task->update_callback = fade_and_rotate_timed_effect;
            register_node(task, project_sprite_chain);
            task_render = task->sprite;
            task_render->tpage_abr = BLEND_SUBTRACT;
            task_render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            task_motion = task->position;
            task_motion->x.w.i = motion->x.w.i;
            task_motion->y.w.i = motion->y.w.i;
            task_motion->z.w.i = motion->z.w.i;
            task_render = task->sprite;
            task_render->scale_x = task_render->scale_y = ONE / 2;
            task_render->color.c.r = task_render->color.c.g = task_render->color.c.b = 0x78;
            task_body->image_data = actor_particle_images;
            task_render->source = &task_body->image_data;
        }
        actor->countdown--;
        if (actor->countdown <= 0) {
            if (entity->target != 0) {
                s32 sound_id;
                sound_id = AUDIO_PLAY_CD_CUE;
                linked_pos = NODE_HEADER(entity->target)->position;
                motion->x.w.i = linked_pos->x.w.i;
                motion->y.w.i = linked_pos->y.w.i;
                motion->z.w.i = actor->target_y;
                sprite->source = actor_effect_impact_sprite_commands;
                sprite->scale_x = sprite->scale_y = 0x400;
                sprite->tpage_abr = BLEND_SUBTRACT;
                motion->z.v += 0x80000;
                sprite->color.c.r = 0x20;
                sprite->color.c.g = 0x20;
                sprite->color.c.b = 0x20;
                actor->step88 = 600;
                actor->color_step = 2;
                actor->accel = 400;
                actor->timer84 = 0;
                actor->spell.phase++;
                sprite->depth_bias = 100;
                play_sound_if_enabled(sound_id);
                return;
            }
state1_cleanup:
            unlink_node(NODE_HEADER(actor));
            actor->spell.phase = BLIND_SPELL_FINISH;
            actor->timer82 = actor->timer84 = 0;
            return;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        return;

    case BLIND_SPELL_GROW:
        actor->timer84++;
        if (actor->timer84 < 5) {
            sprite->scale_y += 3000;
            sprite->scale_x = sprite->scale_y;
        }
        else if (sprite->scale_x >= 0x1001) {
            if (sprite->scale_x >= 0x2EE1) {
                actor->step88 = 700;
            }
            if (sprite->scale_x >= 0x2711) {
                actor->step88 = 500;
            } else if (sprite->scale_x >= 0x2001) {
                actor->step88 = 200;
            } else if (sprite->scale_x >= 0x1801) {
                actor->step88 = 120;
            } else if (sprite->scale_x >= 0x1001) {
                actor->step88 = 60;
            } else if (sprite->scale_x >= 0x801) {
                actor->step88 = 40;
            }
            sprite->scale_x -= actor->step88;
            sprite->scale_y -= actor->step88;
        }
        sprite->angle_z += actor->accel;
        actor->accel += 20;
        color_2 = sprite->color.c.r;
        if (color_2 < 120) {
            if (color_2 < 60) {
                actor->color_step = 4;
            } else {
                actor->color_step = 1;
            }
            sprite->color.c.r += actor->color_step;
            sprite->color.c.g += actor->color_step;
            sprite->color.c.b += actor->color_step;
        }
        particle_count = 0;
        if (actor->timer84 >= 81) {
            actor->timer82 = actor->timer84 = 0;
            actor->spell.phase++;
        }
        do {
            particle_count++;
            shade_2 = (rand() & 0xFF) | 0x80;
            offset_x_2 = (s16)((rand() & 0x7F) - 0x40);
            offset_y_2 = (s16)((rand() & 0x7F) - 0x40);
            offset_z_2 = (s16)((rand() & 0x7F) - 0x40);
            create_accelerating_return_particle(NODE_HEADER(actor), actor->direction, 0xC0C0C0,
                          shade_2, offset_x_2, offset_y_2, offset_z_2);
            more_particles = particle_count < 2;
            if (!more_particles) {
                return;
            }
        } while (1);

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
            create_accelerating_return_particle(NODE_HEADER(actor), actor->direction, 0xC0C0C0,
                          shade, offset_x, offset_y, offset_z);
        }

        sprite->angle_z += actor->accel;
        actor->timer84 += 2;
        if (actor->timer84 >= 61) {
            s32 effect_type;
            s32 room_id;
            actor->timer84 = 40;
            actor->spell.phase++;
            if (try_trigger_target_record_effect(entity->target, 4, entity) == 0) {
                s32 effect_kind;
                effect_kind = (generate_random_value() & 3) + 4;
                effect_type = (actor->spell.variant >> 2) + effect_kind;
                room_id = (current_spell_effect_variant == 0xFF) ? 0xFF : 0x10;
                try_apply_blind_effect(entity->target, room_id, effect_type);
                return;
            }
        }
        return;

    case BLIND_SPELL_TURN_ON:
        if (sprite->scale_x >= 51) {
            sprite->scale_x -= actor->step88 * 2;
            sprite->scale_y -= actor->step88 * 2;
        }
        sprite->angle_z += actor->accel;
        if (sprite->color.c.r >= 7) {
            sprite->color.c.r -= 4;
            sprite->color.c.g -= 4;
            sprite->color.c.b -= 4;
        }
        actor->timer84 -= 2;
        if (actor->timer84 <= 0) {
            actor->timer82 = actor->timer84 = 0;
            actor->spell.phase++;
            return;
        }
        return;

    case BLIND_SPELL_FINISH:
        {
            s32 old_timer;
            old_timer = actor->timer82;
            actor->timer82 = old_timer + 1;
            if ((s16)(old_timer + 1) >= 21) {
                s32 active_flag;
                active_flag = actor_effect_particle_update_flag[0];
                actor->timer82 = old_timer;
                if (active_flag == 0) {
                    g_dungeon_status.active_actor = 0;
                    NODE_MARK_REMOVE(actor);
                    return;
                }
                actor_effect_particle_update_flag[0] = 0;
            }
        }
    }
}
