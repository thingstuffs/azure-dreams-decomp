/* Neasled leaves a fading trail and sends sparks upward on impact. If both sprites are off screen, it attacks immediately. */
#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/object_node_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/spell/neasled.h"
#include "dungeon/data.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/spell_ids.h"
#include "dungeon/effect/particle/vertex_transform.h"
#include "sdk/abs.h"

/* The module's entry pointer. The five-state switch table comes after it. */
void (*const neasled_entry)(DirectionalProjectileBody *, ObjectPosition *, SpriteFrameState *) = update_neasled_spell;

/* spell.phase of the spell. */
enum RangedSpellPhase {
    RANGED_SPELL_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim; with the spell and its target off screen do the damage at once and go to WAIT_PARTS */
    RANGED_SPELL_FLY = 1, /* fly to the target tile, leaving a trail behind; without a target just fade out */
    RANGED_SPELL_HIT = 2, /* wait for the end of the frames, then do the damage and throw particles */
    RANGED_SPELL_FADE_OUT = 3, /* fade to black */
    RANGED_SPELL_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

enum NeasledSpritePhase {
    NEASLED_HIDDEN = 0,
    NEASLED_FADING = 1,
};

/* Updates a projectile effect through launch, flight, impact particles, and fading. */
void update_neasled_spell(DirectionalProjectileBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *owner = effect->spell.caster;
    ObjectNodeHeader *owner_object = NODE_HEADER(owner);
    SpriteFrameState *owner_sprite = NODE_HEADER(owner)->sprite;
    s32 j = FACING_DIRECTION(owner->creature.facing);
    s32 direction_x = dir_step_x[j];
    s32 direction_y = dir_step_y[j];
    ObjectPosition endpoint;
    SVECTOR launch;
    VertexTransformRequest request;
    SVECTOR particle_offset;
    ObjectNodeHeader *object;
    SpriteFrameState *part_sprite;
    SpriteFadeCountdownBody *particle;
    s32 i;
    s32 distance;
    s32 distance_covered;
    s32 step_number;
    s32 heading;

    switch (effect->spell.phase) {
    case RANGED_SPELL_WAIT_RELEASE:
        if (!(*effect->spell.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        if (get_sprite_attachment_offset(owner_object->sprite->source, owner_object->sprite, &launch, 0) == NULL) {
            launch.vx = launch.vy = 0;
            launch.vz = owner_sprite->flags & SPRITE_OFFSCREEN ? -48 : 0;
        }
        position->x.v = owner_object->position->x.v + (launch.vx << 16);
        position->y.v = owner_object->position->y.v + (launch.vy << 16);
        position->z.v = owner_object->position->z.v + (launch.vz << 16);
        object = NODE_HEADER(effect);
        register_node(object, project_sprite_chain);
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->frame_entry = &directional_spell_launch_sprite_frames;
        sprite->source = directional_spell_launch_sprite_frames.source;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        owner->creature.target = scan_actor_along_heading(owner, owner_sprite->tile_x, owner_sprite->tile_y,
                                                          owner->creature.facing, get_spell_range(SPELL_NEASLED));
        if (owner->creature.target == NULL) {
            for (distance = 0; distance < get_spell_range(SPELL_NEASLED); distance++) {
                i = tile_center(owner_sprite->tile_x + direction_x * distance);
                j = tile_center(owner_sprite->tile_y + direction_y * distance);
                if (check_enabled_neighbor_height((u16)i, (u16)j, sample_terrain_surface_height(i, j, TERRAIN_FROM_TOP),
                                                  owner->creature.facing, owner->creature.target) != 0) {
                    break;
                }
            }
            owner->creature.target_tile_x = owner_sprite->tile_x + direction_x * distance;
            owner->creature.target_tile_y = owner_sprite->tile_y + direction_y * distance;
        } else {
            object = NODE_HEADER(owner->creature.target);
            part_sprite = object->sprite;
            if ((part_sprite->flags & SPRITE_OFFSCREEN) && (sprite->flags & SPRITE_OFFSCREEN)) {
                apply_attack_power_and_element_effects(owner->creature.target, 8, effect->spell.variant,
                                                       ACTOR_ELEMENT_WATER, owner->creature.facing, owner, 2);
                effect->spell.phase = RANGED_SPELL_WAIT_PARTS;
                return;
            }
            owner->creature.target_tile_x = part_sprite->tile_x;
            owner->creature.target_tile_y = part_sprite->tile_y;
        }
        endpoint.x.w.i = tile_center(owner->creature.target_tile_x);
        endpoint.y.w.i = tile_center(owner->creature.target_tile_y);
        if (owner->creature.target == NULL) {
            endpoint.z.w.i = sample_terrain_surface_height(endpoint.x.w.i, endpoint.y.w.i,
                                                           owner_object->position->z.w.i - 48);
            if (endpoint.z.w.i >= TERRAIN_NO_FLOOR) {
                endpoint.z.w.i = owner_object->position->z.w.i;
            }
            endpoint.z.w.i -= 48;
        } else {
            endpoint.z.w.i = object->position->z.w.i - 40;
        }
        i = endpoint.x.w.i - position->x.w.i;
        j = endpoint.y.w.i - position->y.w.i;
        distance = abs(i);
        if (distance < abs(j)) {
            distance = abs(j);
        }
        effect->steps_left = 0;
        for (distance_covered = 0; distance_covered < distance << 16; distance_covered += 0xD6666) {
            effect->steps_left++;
        }
        distance = 0;
        for (step_number = 1; step_number <= effect->steps_left; step_number++) {
            distance += step_number;
        }
        effect->step_x = (WORLD_UNITS(i) - direction_x * 0x66666 * effect->steps_left) / distance;
        effect->step_y = (WORLD_UNITS(j) - direction_y * 0x66666 * effect->steps_left) / distance;
        effect->step_z = (endpoint.z.v - position->z.v) / distance;
        position->velocity_x.v = direction_x * 0x66666 + effect->steps_left * effect->step_x;
        position->velocity_y.v = direction_y * 0x66666 + effect->steps_left * effect->step_y;
        position->velocity_z.v = effect->steps_left * effect->step_z;
        effect->initial_steps = effect->steps_left;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        effect->spell.phase++;
        return;

    case RANGED_SPELL_FLY:
        for (i = 20; i >= 0; i--) {
            object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != NULL) {
                part_sprite = object->sprite;
                object->update_callback = update_sprite_fade_countdown_effect;
                particle_offset.vx = -(rand() & 0x1FF);
                particle_offset.vy = particle_offset.vz = 0;
                request.source = &particle_offset;
                request.destination = &particle_offset;
                /* BYTES: 40 for each step, written as 32 and 8; one product differs. */
                j = 0x300 - (effect->initial_steps - effect->steps_left) * 32 -
                    (effect->initial_steps - effect->steps_left) * 8;
                particle = NODE_BODY(object);
                if (j < 0x40) {
                    j = 0x40;
                }
                request.rotation.vx = (rand() & 0xFF) - 0x80;
                request.rotation.vz = (rand() & 0xFF) - 0x80;
                request.rotation.vx += request.rotation.vx <= 0 ? -j : j;
                heading = owner->creature.facing;
                request.rotation.vz += request.rotation.vz <= 0 ? heading - j : j + heading;
                request.translation.vx = 0;
                request.translation.vy = 0;
                request.translation.vz = 0;
                request.count = 1;
                request.rotation_mode = VERTEX_ROT_MATRIX;
                transform_rotated_vertices(&request);
                object->position->x.v = position->x.v + (((rand() & 0x1FF) - 0xFF) << 9);
                object->position->y.v = position->y.v + (((rand() & 0x1FF) - 0xFF) << 9);
                object->position->z.v = position->z.v + (((rand() & 0x1FF) - 0xFF) << 9);
                object->position->x.v += (particle_offset.vx << 12) + (direction_x << 21);
                object->position->y.v += (particle_offset.vy << 12) + (direction_y << 21);
                object->position->z.v += particle_offset.vz << 12;
                object->position->velocity_x.v = position->velocity_x.v >> 3;
                object->position->velocity_y.v = position->velocity_y.v >> 3;
                object->position->velocity_z.v = position->velocity_z.v >> 3;
                part_sprite->scale_x = part_sprite->scale_y = ONE / 2;
                part_sprite->tpage_abr = BLEND_ADD_QUARTER;
                part_sprite->frame_entry = directional_effect_entries;
                part_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                part_sprite->source = directional_effect_entries->source;
                part_sprite->frame_index = 0;
                part_sprite->frame_ticks = 0;
                part_sprite->color.word = COLOR_NEUTRAL;
                particle->owner = effect;
                particle->delay_ticks = rand() & 3;
                particle->phase = NEASLED_HIDDEN;
            }
        }
        position->velocity_x.v -= effect->step_x;
        position->velocity_y.v -= effect->step_y;
        position->velocity_z.v -= effect->step_z;
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->flags &= ~SPRITE_ANIM_DONE;
            sprite->frame_entry = directional_sprite_entries;
            sprite->source = directional_sprite_entries->source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        effect->steps_left--;
        if ((position->x.w.i / TILE_SIZE == owner->creature.target_tile_x &&
             position->y.w.i / TILE_SIZE == owner->creature.target_tile_y &&
             effect->steps_left < 0) ||
            effect->steps_left < -32) {
            if (owner->creature.target == NULL) {
                effect->spell.phase = RANGED_SPELL_FADE_OUT;
                return;
            }
            sprite->frame_entry = shared_effect_sprite_entries;
            sprite->source = shared_effect_sprite_entries->source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = COLOR_BRIGHT_GRAY;
            sprite->tpage_abr = BLEND_ADD;
            position->x.w.i = tile_center(owner->creature.target_tile_x);
            position->y.w.i = tile_center(owner->creature.target_tile_y);
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            effect->spell.phase++;
        }
        return;

    case RANGED_SPELL_HIT:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            if (owner->creature.target != NULL) {
                apply_attack_power_and_element_effects(owner->creature.target, 0xA, effect->spell.variant,
                                                       ACTOR_ELEMENT_WATER, owner->creature.facing, owner, 2);
                for (i = 80; i >= 0; i--) {
                    object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                    if (object != NULL) {
                        part_sprite = object->sprite;
                        object->update_callback = update_rising_damped_sprite_effect;
                        object->position->x.v = position->x.v + (((rand() & 0x3FF) - 0x1FF) << 13);
                        object->position->y.v = position->y.v + (((rand() & 0x3FF) - 0x1FF) << 13);
                        object->position->z.v = position->z.v + (((rand() & 0x3FF) - 0x1FF) << 12);
                        object->position->velocity_x.v = (position->x.v - object->position->x.v) >> 3;
                        object->position->velocity_y.v = (position->y.v - object->position->y.v) >> 3;
                        object->position->velocity_z.v = -((rand() & 0x3FF) << 9);
                        part_sprite->scale_x = part_sprite->scale_y = ONE / 2;
                        part_sprite->tpage_abr = BLEND_ADD;
                        part_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        part_sprite->frame_entry = directional_effect_entries;
                        part_sprite->source = directional_effect_entries->source;
                        part_sprite->frame_index = 0;
                        part_sprite->frame_ticks = 0;
                        part_sprite->color.word = COLOR_NEUTRAL;
                        particle = NODE_BODY(object);
                        particle->owner = effect;
                        particle->delay_ticks = rand() & 3;
                    }
                }
            }
            effect->spell.phase++;
        }
        return;

    case RANGED_SPELL_FADE_OUT:
        sprite->color.word -= 0x101010;
        if (sprite->color.c.r == 0) {
            effect->spell.phase++;
        }
        return;

    case RANGED_SPELL_WAIT_PARTS:
        if (effect->child_flags & SPELL_PART_ALIVE) {
            effect->child_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(effect);
        return;
    }
}

/* Move the effect, count down its timer, then fade its sprite to black. */
void update_sprite_fade_countdown_effect(SpriteFadeCountdownBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    s32 delta_y;
    s32 delta_z;
    s32 fade_step;
    u8 brightness;

    effect->owner->child_flags |= SPELL_PART_ALIVE;

    delta_y = position->velocity_y.v;
    delta_z = position->velocity_z.v;
    position->x.v += position->velocity_x.v;
    position->y.v += delta_y;
    position->z.v += delta_z;

    switch (effect->phase) {
    case NEASLED_HIDDEN:
        effect->delay_ticks--;
        if (effect->delay_ticks <= 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase++;
        }
        break;

    case NEASLED_FADING:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }

        fade_step = (rand() & 0xF) + 9;
        if (fade_step >= sprite->color.c.r) {
            sprite->color.word = 0;
            NODE_MARK_REMOVE(effect);
            return;
        }

        brightness = sprite->color.c.b - fade_step;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        break;
    }
}

/* Move a burst sprite upward ever faster as its sideways speed dies, show it after a short delay, then fade it out
 * and remove it. */
void update_rising_damped_sprite_effect(SpriteFadeCountdownBody *body, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s32 fade_step;
    body->owner->child_flags |= SPELL_PART_ALIVE;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_x.v -= position->velocity_x.v >> 3;
    position->velocity_y.v -= position->velocity_y.v >> 3;
    position->velocity_z.v -= rand() * 4 + 0x4000;

    switch (body->phase) {
    case NEASLED_HIDDEN: {
        s16 ticks_left = --body->delay_ticks;
        if (ticks_left <= 0) {
            register_node(NODE_HEADER(body), project_sprite_chain);
            body->phase++;
        }
        return;
    }
    case NEASLED_FADING:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        fade_step = (rand() & 0xF) + 4;
        if (fade_step >= sprite->color.c.r) {
            sprite->color.word = 0;
            NODE_MARK_REMOVE(body);
            return;
        } else {
            u8 fade_value = sprite->color.c.b - fade_step;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_value;
        }
        break;
    }
}
