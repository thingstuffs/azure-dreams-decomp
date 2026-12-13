#include "engine/graphics/sprite_animation.h"
#include "engine/node/registration.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/audio_commands.h"
/* Directional actor effects and their spiraling particle animation. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/directional_actor.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/motion.h"
#include "dungeon/system.h"

/* Moves to a directional target, emits spiraling particles, and attempts a timed target effect before
   cleanup. */
void update_directional_actor_effect(TimedSpellBody *effect_arg, ObjectPosition *motion_arg, SpriteFrameState *effect_sprite)
{
    ActorRecord *actor;
    ObjectNodeHeader *actor_base;
    ObjectNodeHeader *entity;
    void *target;
    SpriteFrameState *render_state;
    SpiralingSpriteEffectBody *particle;
    register SpriteSourceEntry *sprite_set;
    s32 particles_left;
    register SpriteFrameState *actor_data;
    register s32 timer;
    s32 initial_state;
    s32 dispatch_state;
    s32 ground_z;
    ActorRecord *found_target;
    s32 hit_effect;

    actor = effect_arg->effect.caster;
    timer = effect_arg->ticks_left;
    actor_data = NODE_HEADER(actor)->sprite;
    timer -= 1;
    initial_state = effect_arg->effect.phase;
    effect_arg->ticks_left = timer;
    actor_base = NODE_HEADER(actor);

    if (initial_state == 2) {
        target = actor->target;
        if (target == 0) {
            motion_arg->x.v =
                actor_base->position->x.v;
            motion_arg->y.v =
                actor_base->position->y.v;
            motion_arg->z.v =
                actor_base->position->z.v;
        } else {
            entity = NODE_HEADER(target);
            motion_arg->x.v = (entity->position)->x.v;
            motion_arg->y.v = (entity->position)->y.v;
            motion_arg->z.v = (entity->position)->z.v;
        }

        particles_left = 5;
        sprite_set = (SpriteSourceEntry *)directional_effect_entries;
        do {
            entity = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (entity != 0) {
                register_node(entity, project_sprite_chain);
                render_state = entity->sprite;
                entity->update_callback = shrink_spiraling_sprite_effect;
                particle = NODE_BODY(entity);
                particle->origin.vx = motion_arg->x.w.i;
                particle->origin.vy = motion_arg->y.w.i;
                {
                    s32 particle_z;
                    particle_z = (u16)motion_arg->z.w.i;
                    particle->ticks = 0;
                    particle->angles.vy = 0;
                    particle->angles.vx = 0;
                    particle_z += 0x10;
                    particle->origin.vz = particle_z;
                }
                particle->angles.vz = rand();
                render_state->scale_y = 0x1000;
                render_state->scale_x = 0x1000;
                render_state->tpage_abr = 0x60;
                render_state->frame_entry = sprite_set;
                render_state->flags |= 0xC;
                render_state->source = sprite_set->source;
                render_state->frame_index = 0;
                render_state->frame_ticks = 0;
                particle->parent = effect_arg;
                particle->unk_4C = 0;
            }
            particles_left -= 1;
        } while (particles_left >= 0);
    }

    dispatch_state = effect_arg->effect.phase;
    switch (dispatch_state) {
    case 0:
        if (!(*effect_arg->effect.context & 0x80)) {
            return;
        }
        found_target = scan_actor_along_heading(
            actor, actor_data->tile_x, actor_data->tile_y,
            actor->facing,
            (s16)get_spell_range(0x23));
        actor->target = found_target;
        if (found_target == 0) {
            actor->target_tile_x = actor_data->tile_x;
            actor->target_tile_y = actor_data->tile_y;
        } else {
            render_state = NODE_HEADER(found_target)->sprite;
            if (render_state->flags & 0x8000) {
                if (effect_sprite->flags & 0x8000) {
                    effect_arg->effect.phase = 0xF0;
                    return;
                }
            }
            actor->target_tile_x = render_state->tile_x;
            actor->target_tile_y = render_state->tile_y;
        }
        motion_arg->x.w.i =
            actor_base->position->x.w.i;
        motion_arg->y.w.i =
            actor_base->position->y.w.i;
        motion_arg->z.w.i =
            actor_base->position->z.w.i;
        effect_arg->ticks_left = 8;

        {
            s32 delta_x = actor->target_tile_x;
            s32 origin_x = (u16)motion_arg->x.w.i;
            delta_x <<= 6;
            origin_x -= 0x20;
            delta_x -= origin_x;
            motion_arg->velocity_x.w.i = delta_x;
        }
        motion_arg->velocity_x.v /= ((s16)effect_arg->ticks_left);
        {
            s32 delta_y = actor->target_tile_y;
            s32 origin_y = (u16)motion_arg->y.w.i - 0x20;
            delta_y <<= 6;
            delta_y -= origin_y;
            motion_arg->velocity_y.w.i = delta_y;
        }
        motion_arg->velocity_y.v /= ((s16)effect_arg->ticks_left);
        ground_z = (s16)(actor_base->position->z.w.i - 0x30);
        ground_z = sample_terrain_surface_height((u16)motion_arg->x.w.i,
            (u16)motion_arg->y.w.i, ground_z);
        motion_arg->velocity_z.w.i = ground_z - motion_arg->z.w.i;
        motion_arg->velocity_z.v /= ((s16)effect_arg->ticks_left);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        effect_arg->effect.phase = (u16)((u16)(effect_arg->effect.phase) + (1));
        return;
    case 1:
    {
        s32 next_timer;
        motion_arg->x.v += motion_arg->velocity_x.v;
        motion_arg->y.v += motion_arg->velocity_y.v;
        motion_arg->z.v += motion_arg->velocity_z.v;
        if (((s16)effect_arg->ticks_left) > 0) {
            return;
        }
        if (actor->target != 0) {
            next_timer = 24;
        } else {
            next_timer = 10;
        }
        effect_arg->ticks_left = next_timer;
        effect_arg->effect.phase = (u16)((u16)(effect_arg->effect.phase) + (1));
        return;
    }
    case 2:
    {
        s32 sound_id;
        void *active_target;
        if (((s16)effect_arg->ticks_left) > 0) {
            return;
        }
        active_target = actor->target;
        sound_id = 8;
        if (active_target == 0) {
            effect_arg->ticks_left = 10;
            effect_arg->effect.phase = 0xFF;
            return;
        }
        initialize_timed_motion_step(sound_id, 0x10);
        effect_arg->ticks_left = 6;
        effect_arg->effect.phase = 0xF0;
        return;
    }
    case 0xF0:
        select_target_sprite_scale(actor->target, (s16)effect_arg->ticks_left);
        if (((s16)effect_arg->ticks_left) == 2 &&
            !try_trigger_target_record_effect(actor->target, 2, actor)) {
            if (actor->target->flags14 & 1) {
                if (actor->target != 0) {
                    hit_effect = (current_spell_effect_variant == 0xFF) ? 0xFF : 0x10;
                    try_apply_paralysis_effect(actor->target, hit_effect, 2);
                }
            }
        }
        if (((s16)effect_arg->ticks_left) > 0) {
            return;
        }
        effect_arg->effect.phase = 0xFF;
        return;
    case 0xFF:
        if (((s16)effect_arg->particle_flags) & 0x8000) {
            effect_arg->particle_flags &= 0x7FFF;
            return;
        }
        if (((s16)effect_arg->ticks_left) > 0) {
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_HEADER(effect_arg)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
}

/* Shrinks and recolors a sprite along a rotated, jittered path, looping its animation until its
   lifetime ends. */
void shrink_spiraling_sprite_effect(SpiralingSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    VertexTransformRequest transform;
    Row_818E0D94_OutputVector offset;
    TimedSpellBody *effect_state;
    u16 size;
    s8 shade;

    effect_state = effect->parent;
    effect_state->particle_flags |= 0x8000;
    effect->ticks++;

    size = sprite->scale_y - 0x50;
    sprite->scale_y = size;
    sprite->scale_x = size;

    {
        s32 phase;
        s32 height_jitter;
        s16 height;

        height_jitter = rand() & 0x3F;
        phase = effect->ticks * 0x32;
        height = effect->angles.vz;
        phase += 0xC8;
        height += 0x200;
        height += height_jitter;
        effect->angles.vz = height;
        offset.x = rsin(phase) / 80;
    }
    offset.y = 0;
    {
        s32 z_jitter;
        s32 neg_tick;

        z_jitter = rand() & 3;
        neg_tick = 0 - effect->ticks;
        offset.z = (neg_tick * 4) + z_jitter - 1;
    }

    shade = (offset.x + 0x28) - effect->ticks;
    sprite->color.c.g = shade;
    sprite->color.c.r = shade;
    shade = (offset.x + 0x60) - effect->ticks;
    sprite->color.c.b = shade;

    transform.source = &offset;
    transform.destination = &offset;
    transform.rotation = effect->angles;
    transform.translation = effect->origin;
    transform.count = 1;
    transform.rotation_mode = 0;
    transform_rotated_vertices(&transform);

    position->x.w.i = offset.x;
    position->y.w.i = offset.y;
    position->z.w.i = offset.z;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & 0x6000) {
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
    }

    if (effect->ticks >= 0x20) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
