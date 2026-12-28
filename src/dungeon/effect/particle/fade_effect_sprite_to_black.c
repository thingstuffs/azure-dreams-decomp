#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/object_node_flags.h"
/* Projectile launch and impact sequencing, damped motion, and delayed sprite fading. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle/fade_effect_sprite_to_black.h"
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

/* The module's entry pointer. The five-state switch table comes after it. */
void (*const dungeon_184c800_entry)(DirectionalProjectileBody *, ObjectPosition *, SpriteFrameState *) = update_neasled_spell;

/* The locals of the launch and trail states: a target point, a launch offset, a particle spec handed to
 * transform_rotated_vertices and the particle's velocity vector.
 * The offsets beside the fields count so that the first member of EffectFrame is at 0x20. */
typedef struct ParticleSpec {
    s16 *vec_a;         /* 0x40: both point at vel_x */
    s16 *vec_b;         /* 0x44 */
    s16 yaw;            /* 0x48 */
    s16 pad_4A;
    s16 pitch;          /* 0x4C */
    s16 pad_4E;
    s16 w0;             /* 0x50 */
    s16 w1;
    s16 w2;
    s16 pad_56;
    s16 flag;           /* 0x58 */
    s16 zero;           /* 0x5A */
} ParticleSpec;

typedef struct EffectFrame {
    s16 pad20;
    s16 target_x;       /* 0x22 */
    s16 pad24;
    s16 target_y;       /* 0x26 */
    Fixed1616 target_z; /* 0x28 */
    u8 pad2C[12];
    SVECTOR launch; /* 0x38 */
    ParticleSpec spec;  /* 0x40 */
    u8 pad5C[4];
    s16 vel_x;          /* 0x60 */
    s16 vel_y;
    s16 vel_z;
    s16 pad66;
} EffectFrame;

/* spell.phase of the spell. */
enum RangedSpellPhase {
    RANGED_SPELL_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim; with the spell and its target off screen do the damage at once and go to WAIT_PARTS */
    RANGED_SPELL_FLY = 1, /* fly to the target, leaving a trail behind */
    RANGED_SPELL_HIT = 2, /* wait for the end of the frames, then do the damage and throw particles */
    RANGED_SPELL_FADE_OUT = 3, /* fade to black */
    RANGED_SPELL_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

/* Updates a projectile effect through launch, flight, impact particles, and fading. */
void update_neasled_spell(DirectionalProjectileBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    EffectFrame frame;
    ObjectNodeHeader *owner_object;
    s32 direction_x;
    s32 direction_y;
    s32 target_tile;
    s32 heading;
    SpriteSourceEntry *launch_texture;
    s32 spread_angle;
    s32 target_tile_y;
    void *launch_source;
    s32 angle_offset;
    s32 coord;
    s32 direction_offset;
    s32 accel_x;
    s32 distance_x;
    s32 motion_extent;
    s32 accel_y;
    s32 base_travel;
    s32 elapsed_steps;
    s32 distance_sum;
    s32 covered_distance;
    s32 step_index;
    long sprite_or_step_x;
    s32 step_y;
    SpriteSourceEntry *trail_texture;
    s16 steps_left;
    s32 probe_y;
    s32 probe_x;
    SpriteFrameState *owner_sprite;
    long sprite_work;
    SpriteFrameState *burst_sprite;
    SpriteFadeCountdownBody *particle;
    ObjectNodeHeader *object;
    ActorRecord *owner;

    sprite_or_step_x = (long)sprite;

    owner = effect->spell.caster;
    owner_sprite = NODE_HEADER(owner)->sprite;

    motion_extent = owner->creature.facing >> 8;
    direction_offset = motion_extent & 0xE;
    direction_x = dir_step_x[direction_offset >> 1];
    owner_object = NODE_HEADER(owner);
    sprite_work = dir_step_y[direction_offset / 2];
    direction_y = sprite_work;
    switch (effect->spell.phase) {
    case RANGED_SPELL_WAIT_RELEASE:
        if (*effect->spell.context & ACTION_SPELL_RELEASED) {
            SpriteFrameState *visual;

            if (get_sprite_attachment_offset(owner_object->sprite->source, owner_object->sprite, &frame.launch, 0) == 0) {
                frame.launch.vx = frame.launch.vy = 0;
                frame.launch.vz = owner_sprite->flags & SPRITE_OFFSCREEN ? -0x30 : 0;
            }
            motion->x.v = owner_object->position->x.v
                + (frame.launch.vx << 0x10);
            motion->y.v = owner_object->position->y.v
                + (frame.launch.vy << 0x10);
            motion->z.v = owner_object->position->z.v
                + (frame.launch.vz << 0x10);
            object = NODE_HEADER(effect);
            visual = (SpriteFrameState *)sprite_or_step_x;

            register_node(object, project_sprite_chain);
            visual->scale_x = visual->scale_y = ONE;
            launch_texture = &directional_spell_launch_sprite_frames;
            visual->frame_entry = launch_texture;
            launch_source = launch_texture->source;
            visual->color.word = COLOR_NEUTRAL;
            visual->frame_index = 0;
            visual->frame_ticks = 0;
            visual->tpage_abr = BLEND_ADD;
            visual->source = launch_source;
            visual->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            owner->creature.target = scan_actor_along_heading(owner, owner_sprite->tile_x, owner_sprite->tile_y, owner->creature.facing,
                (sprite_work = get_spell_range(SPELL_NEASLED)));
            if (owner->creature.target == 0) {
                distance_sum = 0;
                step_y = 0;
                sprite_or_step_x = 0;
                while (distance_sum < get_spell_range(SPELL_NEASLED)) {
                    distance_x = tile_center(owner_sprite->tile_x + sprite_or_step_x);
                    motion_extent = tile_center(owner_sprite->tile_y + step_y);
                    probe_y = (u16) motion_extent;
                    probe_x = (u16)distance_x;
                    if (check_enabled_neighbor_height(probe_x, probe_y, sample_terrain_surface_height(probe_x,
                        probe_y, TERRAIN_FROM_TOP),
                        owner->creature.facing, owner->creature.target) != 0) {
                        break;
                    }
                    step_y += direction_y;
                    distance_sum += 1;
                    sprite_or_step_x += direction_x;
                }
                owner->creature.target_tile_x = owner_sprite->tile_x + (direction_x * distance_sum);
                owner->creature.target_tile_y = owner_sprite->tile_y + (direction_y * distance_sum);
            } else {
                object = NODE_HEADER(owner->creature.target);
                sprite_work = (long)object->sprite;
                if ((((SpriteFrameState *)sprite_work)->flags & SPRITE_OFFSCREEN) && (((SpriteFrameState *)sprite_or_step_x)->flags & SPRITE_OFFSCREEN)) {
                    apply_attack_power_and_element_effects(owner->creature.target, 8, effect->spell.variant, ACTOR_ELEMENT_WATER,
                        owner->creature.facing, owner, 2);
                    effect->spell.phase = RANGED_SPELL_WAIT_PARTS;
                    return;
                }
                owner->creature.target_tile_x = ((SpriteFrameState *)sprite_work)->tile_x;
                owner->creature.target_tile_y = ((SpriteFrameState *)sprite_work)->tile_y;
            }
            target_tile = owner->creature.target_tile_x;

            frame.target_x = tile_center(target_tile);
            target_tile = owner->creature.target_tile_y;

            frame.target_y = tile_center(target_tile);
            if (owner->creature.target == 0) {
                frame.target_z.w.i = sample_terrain_surface_height(frame.target_x, frame.target_y,
                    owner_object->position->z.w.i - 0x30);
                if (frame.target_z.w.i >= 0x200) {
                    frame.target_z.w.i = owner_object->position->z.w.i;
                }
                frame.target_z.w.i -= 0x30;
            } else {
                frame.target_z.w.i = object->position->z.w.i - 0x28;
            }
            distance_x = frame.target_x - motion->x.w.i;
            motion_extent = frame.target_y - motion->y.w.i;
            distance_sum = __builtin_abs(distance_x);
            if (distance_sum < __builtin_abs(motion_extent)) {
                distance_sum = __builtin_abs(motion_extent);
            }
            effect->steps_left = 0;
            for (covered_distance = 0; covered_distance < distance_sum << 0x10; covered_distance += 0xD6666) {
                effect->steps_left++;
            }
            distance_sum = 0;
            for (step_index = 1; step_index <= effect->steps_left; step_index++) {
                distance_sum += step_index;
            }
            base_travel = effect->steps_left * 0x66666;
            accel_x = ((distance_x << 0x10) - (direction_x * base_travel)) / distance_sum;
            effect->step_x = accel_x;
            base_travel = effect->steps_left * 0x66666;
            accel_y = ((motion_extent << 0x10) - (direction_y * base_travel)) / distance_sum;
            effect->step_y = accel_y;
            effect->step_z = (frame.target_z.v - motion->z.v) / distance_sum;
            motion->velocity_x.v = ((direction_x * 0x66666)
                + (effect->steps_left * effect->step_x));
            motion->velocity_y.v = ((direction_y * 0x66666)
                + (effect->steps_left * effect->step_y));
            motion->velocity_z.v =
                effect->steps_left * effect->step_z;
            effect->initial_steps = effect->steps_left;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            effect->spell.phase += 1;
            return;
        }
        return;
    case RANGED_SPELL_FLY:
        distance_x = 0x14;
        trail_texture = directional_effect_entries;
spawn_trail:
        object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (object != 0) {
            SpriteFrameState *trail_sprite;

            sprite_work = (long)object->sprite;
            object->update_callback = update_sprite_fade_countdown_effect;
            frame.vel_x = 0 - ((motion_extent = rand()) & 0x1FF);
            frame.vel_y = frame.vel_z = 0;
            frame.spec.vec_a = &frame.vel_x;
            frame.spec.vec_b = &frame.vel_x;
            elapsed_steps = effect->initial_steps - effect->steps_left;
            motion_extent = 0x300 - elapsed_steps * 32 - elapsed_steps * 8;
            particle = NODE_BODY(object);
            if (motion_extent < 0x40) {
                motion_extent = 0x40;
            }
            frame.spec.yaw = (rand() & 0xFF) - 0x80;
            frame.spec.pitch = (rand() & 0xFF) - 0x80;
            angle_offset = frame.spec.yaw;
            if (angle_offset <= 0) {
                spread_angle = angle_offset - motion_extent;
            } else {
                spread_angle = angle_offset + motion_extent;
            }
            angle_offset = frame.spec.pitch;
            frame.spec.yaw = spread_angle;
            heading = owner->creature.facing;
            if (angle_offset <= 0) {
                spread_angle = heading - motion_extent;
            } else {
                spread_angle = motion_extent + heading;
            }
            coord = angle_offset + spread_angle;
            frame.spec.pitch = coord;
            frame.spec.w0 = 0;
            frame.spec.w1 = 0;
            frame.spec.w2 = 0;
            frame.spec.flag = 1;
            frame.spec.zero = 0;
            transform_rotated_vertices(&frame.spec);
            object->position->x.v =
                motion->x.v + ((((motion_extent = rand()) & 0x1FF) - 0xFF) << 9);
            object->position->y.v =
                motion->y.v + ((((motion_extent = rand()) & 0x1FF) - 0xFF) << 9);
            object->position->z.v =
                motion->z.v + ((((motion_extent = rand()) & 0x1FF) - 0xFF) << 9);
            object->position->x.v += (frame.vel_x << 0xC) + (direction_x << 0x15);
            object->position->y.v += (frame.vel_y << 0xC) + (direction_y << 0x15);
            object->position->z.v += frame.vel_z << 0xC;
            object->position->velocity_x.v =
                motion->velocity_x.v >> 3;
            object->position->velocity_y.v =
                motion->velocity_y.v >> 3;
            object->position->velocity_z.v =
                motion->velocity_z.v >> 3;
            trail_sprite = (SpriteFrameState *)sprite_work;

            trail_sprite->scale_x = trail_sprite->scale_y = ONE / 2;
            trail_sprite->tpage_abr = BLEND_ADD_QUARTER;
            trail_sprite->frame_entry = trail_texture;
            trail_sprite->flags = trail_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            trail_sprite->source = trail_texture->source;
            trail_sprite->frame_index = 0;
            trail_sprite->frame_ticks = 0;
            trail_sprite->color.word = COLOR_NEUTRAL;
            particle->owner = effect;
            particle->delay_ticks = (sprite_work = rand()) & 3;
            particle->phase = 0;
        }
        distance_x -= 1;
        if (distance_x < 0) {
            SpriteFrameState *visual_2;

            motion->velocity_x.v -= effect->step_x;
            motion->velocity_y.v -= effect->step_y;
            motion->velocity_z.v -= effect->step_z;
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
            visual_2 = (SpriteFrameState *)sprite_or_step_x;

            advance_sprite_animation_and_textures(visual_2);
            if (visual_2->flags & SPRITE_ANIM_DONE) {
                visual_2->flags &= ~SPRITE_ANIM_DONE;
                visual_2->frame_entry = directional_sprite_entries;
                visual_2->source = directional_sprite_entries->source;
                visual_2->frame_index = 0;
                visual_2->frame_ticks = 0;
            }
            steps_left = --effect->steps_left;
            coord = motion->x.w.i;
            if (coord < 0) {
                coord += TILE_SIZE - 1;
            }
            if (((coord >> TILE_SHIFT) == owner->creature.target_tile_x
                    && motion->y.w.i / TILE_SIZE == owner->creature.target_tile_y
                    && steps_left < 0)
                || effect->steps_left < -0x20) {
                SpriteFrameState *visual;

                if (owner->creature.target == 0) {
                    effect->spell.phase = RANGED_SPELL_FADE_OUT;
                    return;
                }
                visual = (SpriteFrameState *)sprite_or_step_x;

                visual->frame_entry = shared_effect_sprite_entries;
                visual->source = shared_effect_sprite_entries->source;
                visual->frame_index = 0;
                visual->frame_ticks = 0;
                visual->color.word = 0xC0C0C0;
                visual->tpage_abr = BLEND_ADD;
                target_tile = owner->creature.target_tile_x;

                motion->x.w.i = tile_center(target_tile);
                target_tile_y = owner->creature.target_tile_y;
                motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
                motion->y.w.i = tile_center(target_tile_y);
                effect->spell.phase += 1;
                return;
            }
        } else {
            goto spawn_trail;
        }
        return;
    case RANGED_SPELL_HIT: {
        SpriteFrameState *visual = (SpriteFrameState *)sprite_or_step_x;

        advance_sprite_animation_and_textures(visual);
        if (visual->flags & SPRITE_ANIM_DONE) {
            if (owner->creature.target != 0) {
                apply_attack_power_and_element_effects(owner->creature.target, 0xA, effect->spell.variant, ACTOR_ELEMENT_WATER,
                    owner->creature.facing, owner, 2);
                for (distance_x = 0x50; distance_x >= 0; distance_x--) {
                    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                    if (object != 0) {
                        burst_sprite = object->sprite;
                        object->update_callback = update_rising_damped_sprite_effect;
                        object->position->x.v =
                            motion->x.v
                                + ((((sprite_work = rand()) & 0x3FF) - 0x1FF) << 0xD);
                        object->position->y.v =
                            motion->y.v
                                + ((((sprite_work = rand()) & 0x3FF) - 0x1FF) << 0xD);
                        object->position->z.v =
                            motion->z.v + ((((sprite_work = rand()) & 0x3FF) - 0x1FF) << 0xC);
                        object->position->velocity_x.v = (motion->x.v
                            - object->position->x.v) >> 3;
                        object->position->velocity_y.v = (motion->y.v
                            - object->position->y.v) >> 3;
                        object->position->velocity_z.v =
                            (0 - (((sprite_work = rand()) & 0x3FF) << 9));
                        burst_sprite->scale_x = burst_sprite->scale_y = ONE / 2;
                        burst_sprite->tpage_abr = BLEND_ADD;
                        burst_sprite->frame_entry = directional_effect_entries;
                        burst_sprite->flags = burst_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                        burst_sprite->source = directional_effect_entries->source;
                        burst_sprite->frame_index = 0;
                        burst_sprite->frame_ticks = 0;
                        burst_sprite->color.word = COLOR_NEUTRAL;
                        particle = NODE_BODY(object);
                        particle->owner = effect;
                        particle->delay_ticks = (motion_extent = rand()) & 3;
                    }
                }
            }
            effect->spell.phase += 1;
            return;
        }
        return;
    }
    case RANGED_SPELL_FADE_OUT: {
        SpriteFrameState *visual = (SpriteFrameState *)sprite_or_step_x;

        visual->color.word -= 0x101010;
        if ((u8) visual->color.word == 0) {
            effect->spell.phase += 1;
            return;
        }
        return;
    }
    case RANGED_SPELL_WAIT_PARTS:
        if (effect->child_flags & SPELL_PART_ALIVE) {
            effect->child_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(effect);
        return;
    }
}

/* Move the effect, count down its timer, then fade its sprite to black. */
void update_sprite_fade_countdown_effect(SpriteFadeCountdownBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 delta_y;
    s32 delta_z;
    s32 fade_step;
    u8 brightness;

    effect->owner->child_flags |= SPELL_PART_ALIVE;

    delta_y = motion->velocity_y.v;
    delta_z = motion->velocity_z.v;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += delta_y;
    motion->z.v += delta_z;

    switch (effect->phase) {
    case 0:
        effect->delay_ticks--;
        if (effect->delay_ticks <= 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase++;
        }
        break;

    case 1:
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
void update_rising_damped_sprite_effect(SpriteFadeCountdownBody *body, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 fade_step;
    body->owner->child_flags |= SPELL_PART_ALIVE;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v -= motion->velocity_x.v >> 3;
    motion->velocity_y.v -= motion->velocity_y.v >> 3;
    motion->velocity_z.v -= rand() * 4 + 0x4000;

    switch (body->phase) {
    case 0: {
        s16 ticks_left = --body->delay_ticks;
        if (ticks_left <= 0) {
            register_node(NODE_HEADER(body), project_sprite_chain);
            body->phase++;
        }
        return;
    }
    case 1:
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
