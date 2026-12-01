#include "engine/node/registration.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/audio_commands.h"
/* Directional actor effects and their spiraling particle animation. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/directional_actor.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/motion.h"
#include "dungeon/system.h"

/* Moves to a directional target, emits spiraling particles, and attempts a timed target effect before
   cleanup. */
void update_directional_actor_effect(EntityRec *effect_arg, Row_818E0800_S_818E0800_2 *motion_arg, Row_818E0800_S_818E0800_10 *actor_state)
{
    Row_818E0800_S_818E0800_1 *actor;
    Row_818E0800_S_818E0800_3 *actor_base;
    ObjectNodeHeader *entity;
    void *target;
    SpriteFrameState *render_state;
    SpiralingSpriteEffectBody *particle;
    register void *sprite_set;
    s32 particles_left;
    register Row_818E0800_S_818E0800_8 *actor_data;
    register s32 timer;
    s32 initial_state;
    s32 dispatch_state;
    s32 ground_z;
    Row_818E0800_S_818E0800_9_pre *found_target;
    s32 hit_effect;

    actor = ((Row_818E0800_S_818E0800_1 *)effect_arg->x.v);
    timer = effect_arg->unk_50;
    actor_data = ((Row_818E0800_S_818E0800_1_pre *)actor)[-1].unk_00;
    timer -= 1;
    initial_state = effect_arg->z.w.i;
    effect_arg->unk_50 = timer;
    actor_base = (Row_818E0800_S_818E0800_3 *)((u8 *)actor - 0x20);

    if (initial_state == 2) {
        target = actor->unk_60;
        if (target == 0) {
            motion_arg->unk_00.v =
                ((Row_818E0800_S_818E0800_12 *)(actor_base->unk_08))->unk_00.v;
            motion_arg->unk_04.v =
                ((Row_818E0800_S_818E0800_12 *)(actor_base->unk_08))->unk_04.v;
            motion_arg->unk_08.v =
                ((Row_818E0800_S_818E0800_13 *)(actor_base->unk_08))->unk_08;
        } else {
            entity = (u8 *)target - 0x20;
            motion_arg->unk_00.v = (entity->position)->x.v;
            motion_arg->unk_04.v = (entity->position)->y.v;
            motion_arg->unk_08.v = (entity->position)->z.v;
        }

        particles_left = 5;
        sprite_set = directional_effect_entries;
        do {
            entity = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (entity != 0) {
                register_node(entity, project_sprite_chain);
                render_state = entity->sprite;
                entity->update_callback = shrink_spiraling_sprite_effect;
                particle = NODE_BODY(entity);
                particle->origin.x = motion_arg->unk_00.unsigned_parts.integer;
                particle->origin.y = motion_arg->unk_04.unsigned_parts.integer;
                {
                    s32 particle_z;
                    particle_z = motion_arg->unk_08.unsigned_parts.integer;
                    particle->ticks = 0;
                    particle->angles.y = 0;
                    particle->angles.x = 0;
                    particle_z += 0x10;
                    particle->origin.z = particle_z;
                }
                particle->angles.z = rand();
                render_state->scale_y = 0x1000;
                render_state->scale_x = 0x1000;
                render_state->tpage_abr = 0x60;
                render_state->frame_entry = sprite_set;
                render_state->flags |= 0xC;
                render_state->source = ((Row_818E0800_S_818E0800_7 *)sprite_set)->unk_04;
                render_state->unk_04 = 0;
                render_state->frame_ticks = 0;
                particle->parent = effect_arg;
                particle->unk_4C = 0;
            }
            particles_left -= 1;
        } while (particles_left >= 0);
    }

    dispatch_state = effect_arg->z.w.i;
    switch (dispatch_state) {
    case 0:
        if (!(((Row_818E0800_S_818E0800_14 *)(((void *)effect_arg->y.v)))->unk_00 & 0x80)) {
            return;
        }
        found_target = scan_actor_along_heading(
            (ActorRecord *)actor, actor_data->unk_24, actor_data->unk_25,
            actor->unk_2A,
            (s16)get_spell_range(0x23));
        actor->unk_60 = found_target;
        if (found_target == 0) {
            actor->unk_72 = actor_data->unk_24;
            actor->unk_73 = actor_data->unk_25;
        } else {
            render_state = found_target[-1].unk_00;
            if (render_state->flags & 0x8000) {
                if (actor_state->unk_14 & 0x8000) {
                    effect_arg->z.w.i = 0xF0;
                    return;
                }
            }
            actor->unk_72 = render_state->tile_x;
            actor->unk_73 = render_state->tile_y;
        }
        motion_arg->unk_00.unsigned_parts.integer =
            ((Row_818E0800_S_818E0800_12 *)(actor_base->unk_08))->unk_00.unsigned_parts.integer;
        motion_arg->unk_04.unsigned_parts.integer =
            ((Row_818E0800_S_818E0800_12 *)(actor_base->unk_08))->unk_04.unsigned_parts.integer;
        motion_arg->unk_08.unsigned_parts.integer =
            ((Row_818E0800_S_818E0800_12 *)(actor_base->unk_08))->unk_0A;
        effect_arg->unk_50 = 8;

        {
            s32 delta_x = actor->unk_72;
            s32 origin_x = motion_arg->unk_00.unsigned_parts.integer;
            delta_x <<= 6;
            origin_x -= 0x20;
            delta_x -= origin_x;
            motion_arg->unk_0C.at02.v = delta_x;
        }
        motion_arg->unk_0C.at00.v /= ((s16)effect_arg->unk_50);
        {
            s32 delta_y = actor->unk_73;
            s32 origin_y = motion_arg->unk_04.unsigned_parts.integer - 0x20;
            delta_y <<= 6;
            delta_y -= origin_y;
            motion_arg->unk_10.at02.v = delta_y;
        }
        motion_arg->unk_10.at00.v /= ((s16)effect_arg->unk_50);
        ground_z = (s16)(((Row_818E0800_S_818E0800_12 *)(actor_base->unk_08))->unk_0A - 0x30);
        ground_z = sample_terrain_surface_height(motion_arg->unk_00.unsigned_parts.integer,
            motion_arg->unk_04.unsigned_parts.integer, ground_z);
        motion_arg->unk_14.at02.v = ground_z - motion_arg->unk_08.unsigned_parts.integer;
        motion_arg->unk_14.at00.v /= ((s16)effect_arg->unk_50);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        effect_arg->z.w.i = (u16)((u16)(effect_arg->z.w.i) + (1));
        return;
    case 1:
    {
        s32 next_timer;
        motion_arg->unk_00.v += motion_arg->unk_0C.at00.v;
        motion_arg->unk_04.v += motion_arg->unk_10.at00.v;
        motion_arg->unk_08.v += motion_arg->unk_14.at00.v;
        if (((s16)effect_arg->unk_50) > 0) {
            return;
        }
        if (actor->unk_60 != 0) {
            next_timer = 24;
        } else {
            next_timer = 10;
        }
        effect_arg->unk_50 = next_timer;
        effect_arg->z.w.i = (u16)((u16)(effect_arg->z.w.i) + (1));
        return;
    }
    case 2:
    {
        s32 sound_id;
        void *active_target;
        if (((s16)effect_arg->unk_50) > 0) {
            return;
        }
        active_target = actor->unk_60;
        sound_id = 8;
        if (active_target == 0) {
            effect_arg->unk_50 = 10;
            effect_arg->z.w.i = 0xFF;
            return;
        }
        initialize_timed_motion_step(sound_id, 0x10);
        effect_arg->unk_50 = 6;
        effect_arg->z.w.i = 0xF0;
        return;
    }
    case 0xF0:
        select_target_sprite_scale(actor->unk_60, (s16)effect_arg->unk_50);
        if (((s16)effect_arg->unk_50) == 2 &&
            !try_trigger_target_record_effect(actor->unk_60, 2, actor)) {
            if (((Row_818E0800_S_818E0800_15 *)(actor->unk_60))->unk_14 & 1) {
                if (actor->unk_60 != 0) {
                    hit_effect = (current_spell_effect_variant == 0xFF) ? 0xFF : 0x10;
                    try_apply_paralysis_effect(actor->unk_60, hit_effect, 2);
                }
            }
        }
        if (((s16)effect_arg->unk_50) > 0) {
            return;
        }
        effect_arg->z.w.i = 0xFF;
        return;
    case 0xFF:
        if (((s16)effect_arg->unk_52) & 0x8000) {
            effect_arg->unk_52 &= 0x7FFF;
            return;
        }
        if (((s16)effect_arg->unk_50) > 0) {
            return;
        }
        g_dungeon_status.active_actor = 0;
        ((Row_818E0800_S_818E0800_0_pre *)effect_arg)[-1].unk_00 |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
}

/* Shrinks and recolors a sprite along a rotated, jittered path, looping its animation until its
   lifetime ends. */
void shrink_spiraling_sprite_effect(SpiralingSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    Row_818E0D94_CallRecord transform;
    Row_818E0D94_OutputVector offset;
    EntityRec *effect_state;
    u16 size;
    s8 shade;

    effect_state = effect->parent;
    effect_state->unk_52 |= 0x8000;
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
        height = effect->angles.z;
        phase += 0xC8;
        height += 0x200;
        height += height_jitter;
        effect->angles.z = height;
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

    transform.field0 = &offset;
    transform.field4 = &offset;
    transform.field8 = effect->angles;
    transform.field10 = effect->origin;
    transform.field18 = 1;
    transform.field1A = 0;
    transform_rotated_vertices(&transform);

    position->x.w.i = offset.x;
    position->y.w.i = offset.y;
    position->z.w.i = offset.z;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & 0x6000) {
        sprite->unk_04 = 0;
        sprite->frame_ticks = 0;
    }

    if (effect->ticks >= 0x20) {
        u8 *flags_page;

        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        flags_page = (u8 *)0x80080000;
        ((ObjectFlagBlock *)(flags_page + 0x14A0))->flags |= OBJECT_REMOVE_PENDING;
    }
}
