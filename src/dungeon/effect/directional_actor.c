#include "engine/graphics/sprite_animation.h"
#include "engine/node/registration.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/audio_commands.h"
/* Directional actor effects and their spiraling particle animation. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/directional_actor.h"
#include "shared/object_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_property_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/sprite_source.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/motion.h"
#include "dungeon/system.h"
#include "slus.h"
#include "shared/spell_ids.h"

/* SpellEffectHeader.phase of update_lebind_spell. */
enum SpiralParalysisPhase {
    SPIRAL_PARALYSIS_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim at the first actor ahead */
    SPIRAL_PARALYSIS_FLY = 1, /* eight ticks to the target tile */
    SPIRAL_PARALYSIS_SPIRAL = 2, /* new spiraling sprites every tick */
    SPIRAL_PARALYSIS_HIT = 0xF0, /* change the size of the target, try to paralyse it when two ticks are left; only a target of fire can be */
    SPIRAL_PARALYSIS_WAIT_PARTS = 0xFF, /* wait until no part is left, then remove */
};

/* Moves to a directional target, emits spiraling particles, and attempts a timed target effect before
   cleanup. */
void update_lebind_spell(TimedSpellBody *effect_arg, ObjectPosition *motion, SpriteFrameState *effect_sprite)
{
    ActorRecord *actor;
    ObjectNodeHeader *actor_base;
    ObjectNodeHeader *entity;
    void *target;
    SpriteFrameState *render_state;
    SpiralingSpriteEffectBody *particle;
    SpriteSourceEntry *sprite_set;
    s32 particles_left;
    SpriteFrameState *actor_data;
    s32 initial_state;
    s32 dispatch_state;
    s16 ground_z;
    ActorRecord *found_target;
    s32 hit_effect;
    s32 delta_x;
    s32 origin_x;
    s32 delta_y;
    s32 origin_y;

    actor = effect_arg->effect.caster;
    actor_data = NODE_HEADER(actor)->sprite;
    initial_state = effect_arg->effect.phase; effect_arg->ticks_left--;
    actor_base = NODE_HEADER(actor);

    if (initial_state == SPIRAL_PARALYSIS_SPIRAL) {
        target = actor->creature.target;
        if (target == 0) {
            motion->x.v =
                actor_base->position->x.v;
            motion->y.v =
                actor_base->position->y.v;
            motion->z.v =
                actor_base->position->z.v;
        } else {
            entity = NODE_HEADER(target);
            motion->x.v = entity->position->x.v;
            motion->y.v = entity->position->y.v;
            motion->z.v = entity->position->z.v;
        }

        particles_left = 5;
        sprite_set = directional_effect_entries;
        while (particles_left >= 0) {
            entity = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (entity != 0) {
                s32 particle_z;

                register_node(entity, project_sprite_chain);
                render_state = entity->sprite;
                entity->update_callback = shrink_spiraling_sprite_effect;
                particle = NODE_BODY(entity);
                particle->origin.vx = motion->x.w.i;
                particle->origin.vy = motion->y.w.i;
                particle_z = (u16)motion->z.w.i;
                particle->ticks = 0;
                particle->angles.vy = 0;
                particle->angles.vx = 0;
                particle_z += 0x10;
                particle->origin.vz = particle_z;
                particle->angles.vz = rand();
                render_state->scale_x = render_state->scale_y = ONE;
                render_state->tpage_abr = BLEND_ADD_QUARTER;
                render_state->frame_entry = sprite_set;
                render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                render_state->source = sprite_set->source;
                render_state->frame_index = 0;
                render_state->frame_ticks = 0;
                particle->parent = effect_arg;
                particle->initial_state = 0;
            }
            particles_left -= 1;
        }
    }

    dispatch_state = effect_arg->effect.phase;
    switch (dispatch_state) {
    case SPIRAL_PARALYSIS_WAIT_RELEASE:
        if (!(*effect_arg->effect.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        found_target = scan_actor_along_heading(
            actor, actor_data->tile_x, actor_data->tile_y,
            actor->creature.facing,
            get_spell_range(SPELL_LEBIND));
        actor->creature.target = found_target;
        if (found_target == 0) {
            actor->creature.target_tile_x = actor_data->tile_x;
            actor->creature.target_tile_y = actor_data->tile_y;
        } else {
            render_state = NODE_HEADER(found_target)->sprite;
            if (render_state->flags & SPRITE_OFFSCREEN) {
                if (effect_sprite->flags & SPRITE_OFFSCREEN) {
                    effect_arg->effect.phase = SPIRAL_PARALYSIS_HIT;
                    return;
                }
            }
            actor->creature.target_tile_x = render_state->tile_x;
            actor->creature.target_tile_y = render_state->tile_y;
        }
        motion->x.w.i =
            actor_base->position->x.w.i;
        motion->y.w.i =
            actor_base->position->y.w.i;
        motion->z.w.i =
            actor_base->position->z.w.i;
        effect_arg->ticks_left = 8;

        delta_x = actor->creature.target_tile_x;
        origin_x = (u16)motion->x.w.i;
        delta_x <<= TILE_SHIFT;
        origin_x -= TILE_SIZE / 2;
        delta_x -= origin_x;
        motion->velocity_x.w.i = delta_x;
        motion->velocity_x.v /= effect_arg->ticks_left;
        delta_y = actor->creature.target_tile_y;
        origin_y = (u16)motion->y.w.i - TILE_SIZE / 2;
        delta_y <<= TILE_SHIFT;
        delta_y -= origin_y;
        motion->velocity_y.w.i = delta_y;
        motion->velocity_y.v /= effect_arg->ticks_left;
        ground_z = actor_base->position->z.w.i - 0x30;
        ground_z = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, ground_z);
        motion->velocity_z.w.i = ground_z - motion->z.w.i;
        motion->velocity_z.v /= effect_arg->ticks_left;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        effect_arg->effect.phase += 1;
        return;
    case SPIRAL_PARALYSIS_FLY:
    {
        s32 next_timer;
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (effect_arg->ticks_left > 0) {
            return;
        }
        if (actor->creature.target != 0) {
            next_timer = 24;
        } else {
            next_timer = 10;
        }
        effect_arg->ticks_left = next_timer;
        effect_arg->effect.phase += 1;
        return;
    }
    case SPIRAL_PARALYSIS_SPIRAL:
    {
        s32 sound_id;
        void *active_target;
        if (effect_arg->ticks_left > 0) {
            return;
        }
        active_target = actor->creature.target;
        sound_id = 8;
        if (active_target == 0) {
            effect_arg->ticks_left = 10;
            effect_arg->effect.phase = SPIRAL_PARALYSIS_WAIT_PARTS;
            return;
        }
        start_camera_shake(sound_id, 0x10);
        effect_arg->ticks_left = 6;
        effect_arg->effect.phase = SPIRAL_PARALYSIS_HIT;
        return;
    }
    case SPIRAL_PARALYSIS_HIT:
        select_target_sprite_scale(actor->creature.target, effect_arg->ticks_left);
        if (effect_arg->ticks_left == 2 &&
            !try_reflect_spell_with_mirror(actor->creature.target, ACTOR_ELEMENT_WATER, actor)) {
            if (actor->creature.target->creature.property_flags & ACTOR_ELEMENT_FIRE) {
                if (actor->creature.target != 0) {
                    hit_effect = (current_spell_effect_variant == 0xFF) ? 0xFF : 0x10;
                    try_apply_paralysis_effect(actor->creature.target, hit_effect, 2);
                }
            }
        }
        if (effect_arg->ticks_left > 0) {
            return;
        }
        effect_arg->effect.phase = SPIRAL_PARALYSIS_WAIT_PARTS;
        return;
    case SPIRAL_PARALYSIS_WAIT_PARTS:
        if (effect_arg->particle_flags & SPELL_PART_ALIVE) {
            effect_arg->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        if (effect_arg->ticks_left > 0) {
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(effect_arg);
        return;
    }
}

/* Shrinks and recolors a sprite along a rotated, jittered path, looping its animation until its
   lifetime ends. */
void shrink_spiraling_sprite_effect(SpiralingSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 phase;
    s32 height_jitter;
    s16 height;
    s32 z_jitter;
    s32 neg_tick;
    VertexTransformRequest transform;
    SVECTOR offset;
    u16 size;
    s8 shade;

    effect->parent->particle_flags |= SPELL_PART_ALIVE;
    effect->ticks++;

    size = sprite->scale_y - 0x50;
    sprite->scale_x = sprite->scale_y = size;

    height_jitter = rand() & 0x3F;
    phase = effect->ticks * 0x32;
    height = effect->angles.vz;
    phase += 0xC8;
    height += 0x200;
    height += height_jitter;
    effect->angles.vz = height;
    offset.vx = rsin(phase) / 80;
    offset.vy = 0;

    z_jitter = rand() & 3;
    neg_tick = 0 - effect->ticks;
    offset.vz = (neg_tick * 4) + z_jitter - 1;

    shade = ((u16)offset.vx + 0x28) - effect->ticks;
    sprite->color.c.r = sprite->color.c.g = shade;
    shade = ((u16)offset.vx + 0x60) - effect->ticks;
    sprite->color.c.b = shade;

    transform.source = &offset;
    transform.destination = &offset;
    transform.rotation = effect->angles;
    transform.translation = effect->origin;
    transform.count = 1;
    transform.rotation_mode = 0;
    transform_rotated_vertices(&transform);

    position->x.w.i = offset.vx;
    position->y.w.i = offset.vy;
    position->z.w.i = offset.vz;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & SPRITE_ANIM_DONE) {
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
    }

    if (effect->ticks >= 0x20) {
        NODE_MARK_REMOVE(effect);
    }
}
