#include "engine/graphics/sprite_animation.h"
#include "engine/node/registration.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/audio_commands.h"
/* Directional actor effects and their spiraling particle animation. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/spell/lebind/paralysis_and_spiraling_sprites.h"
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

#define SET_SPIRAL_ORIGIN(motion, source) { \
    (motion)->x.v = (source)->position->x.v; \
    (motion)->y.v = (source)->position->y.v; \
    (motion)->z.v = (source)->position->z.v; \
}

/* Moves to a directional target, emits spiraling particles, and attempts a timed target effect before
   cleanup. */
void update_lebind_spell(TimedSpellBody *body, ObjectPosition *motion, SpriteFrameState *effect_sprite)
{
    ActorRecord *actor;
    ObjectNodeHeader *actor_header;
    ObjectNodeHeader *target_or_particle;
    ActorRecord *target;
    SpriteFrameState *render_state;
    SpiralingSpriteEffectBody *particle;
    SpriteSourceEntry *sprite_set;
    s32 particle_index;
    SpriteFrameState *caster_sprite;
    s32 initial_state;
    s16 ground_z;
    ActorRecord *found_target;
    s32 chance;

    actor = body->effect.caster;
    caster_sprite = NODE_HEADER(actor)->sprite;
    initial_state = body->effect.phase; body->ticks_left--;
    actor_header = NODE_HEADER(actor);

    if (initial_state == SPIRAL_PARALYSIS_SPIRAL) {
        target = actor->creature.target;
        if (target == 0) {
            SET_SPIRAL_ORIGIN(motion, actor_header);
        } else {
            target_or_particle = NODE_HEADER(target);
            SET_SPIRAL_ORIGIN(motion, target_or_particle);
        }

        for (particle_index = 5, sprite_set = directional_effect_entries; particle_index >= 0; particle_index--) {
            target_or_particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (target_or_particle != 0) {
                s32 particle_z;

                register_node(target_or_particle, project_sprite_chain);
                render_state = target_or_particle->sprite;
                target_or_particle->update_callback = shrink_spiraling_sprite_effect;
                particle = NODE_BODY(target_or_particle);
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
                particle->parent = body;
                particle->initial_state = 0;
            }
        }
    }

    switch (body->effect.phase) {
    case SPIRAL_PARALYSIS_WAIT_RELEASE:
        if (!(*body->effect.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        found_target = scan_actor_along_heading(
            actor, caster_sprite->tile_x, caster_sprite->tile_y,
            actor->creature.facing,
            get_spell_range(SPELL_LEBIND));
        actor->creature.target = found_target;
        if (found_target == 0) {
            actor->creature.target_tile_x = caster_sprite->tile_x;
            actor->creature.target_tile_y = caster_sprite->tile_y;
        } else {
            render_state = NODE_HEADER(found_target)->sprite;
            if (render_state->flags & SPRITE_OFFSCREEN) {
                if (effect_sprite->flags & SPRITE_OFFSCREEN) {
                    body->effect.phase = SPIRAL_PARALYSIS_HIT;
                    return;
                }
            }
            actor->creature.target_tile_x = render_state->tile_x;
            actor->creature.target_tile_y = render_state->tile_y;
        }
        motion->x.w.i =
            actor_header->position->x.w.i;
        motion->y.w.i =
            actor_header->position->y.w.i;
        motion->z.w.i =
            actor_header->position->z.w.i;
        body->ticks_left = 8;

        motion->velocity_x.w.i = distance_to_tile_center(actor->creature.target_tile_x, (u16)motion->x.w.i);
        motion->velocity_x.v /= body->ticks_left;
        motion->velocity_y.w.i = distance_to_tile_center(actor->creature.target_tile_y, (u16)motion->y.w.i);
        motion->velocity_y.v /= body->ticks_left;
        ground_z = actor_header->position->z.w.i - 0x30;
        ground_z = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, ground_z);
        motion->velocity_z.w.i = ground_z - motion->z.w.i;
        motion->velocity_z.v /= body->ticks_left;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        body->effect.phase += 1;
        return;
    case SPIRAL_PARALYSIS_FLY:
    {
        s32 next_timer;
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (body->ticks_left > 0) {
            return;
        }
        if (actor->creature.target != 0) {
            next_timer = 24;
        } else {
            next_timer = 10;
        }
        body->ticks_left = next_timer;
        body->effect.phase += 1;
        return;
    }
    case SPIRAL_PARALYSIS_SPIRAL:
        if (body->ticks_left > 0) {
            return;
        }
        if (actor->creature.target == 0) {
            body->ticks_left = 10;
            body->effect.phase = SPIRAL_PARALYSIS_WAIT_PARTS;
            return;
        }
        start_camera_shake(8, 0x10);
        body->ticks_left = TARGET_SCALE_PAIR_COUNT;
        body->effect.phase = SPIRAL_PARALYSIS_HIT;
        return;
    case SPIRAL_PARALYSIS_HIT:
        select_target_sprite_scale(actor->creature.target, body->ticks_left);
        if (body->ticks_left == 2 &&
            !try_reflect_spell_with_mirror(actor->creature.target, ACTOR_ELEMENT_WATER, actor)) {
            if (actor->creature.target->creature.property_flags & ACTOR_ELEMENT_FIRE) {
                if (actor->creature.target != 0) {
                    chance = (current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL) ? 0xFF : 0x10;
                    try_apply_paralysis_effect(actor->creature.target, chance, 2);
                }
            }
        }
        if (body->ticks_left > 0) {
            return;
        }
        body->effect.phase = SPIRAL_PARALYSIS_WAIT_PARTS;
        return;
    case SPIRAL_PARALYSIS_WAIT_PARTS:
        if (body->particle_flags & SPELL_PART_ALIVE) {
            body->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        if (body->ticks_left > 0) {
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(body);
        return;
    }
}

#undef SET_SPIRAL_ORIGIN

/* Shrinks and recolors a sprite along a rotated, jittered path, looping its animation until its
   lifetime ends. */
void shrink_spiraling_sprite_effect(SpiralingSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 phase;
    s32 angle_jitter;
    s16 angle_z;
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

    angle_jitter = rand() & 0x3F;
    phase = effect->ticks * 0x32;
    angle_z = effect->angles.vz;
    phase += 0xC8;
    angle_z += ANGLE_STEP;
    angle_z += angle_jitter;
    effect->angles.vz = angle_z;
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
    transform.rotation_mode = VERTEX_ROT_MATRIX;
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
