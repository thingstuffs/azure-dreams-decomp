#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/object_node_flags.h"
/* Projectile launch and impact sequencing, damped motion, and delayed sprite fading. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle/fade_effect_sprite_to_black.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/system.h"

/* Loader entry pointer; gcc emits the five-state switch table after alignment. */
void (*const dungeon_184c800_entry)(DirectionalProjectileBody *, ObjectPosition *, SpriteFrameState *) = update_directional_actor_effect;

/* The stack frame of the launch/trail states: a target point, a launch offset, a particle spec handed to transform_rotated_vertices
 * and the particle's velocity vector (offsets are from the frame base; the frame starts at sp+0x20). */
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

/* Updates a projectile effect through launch, flight, impact particles, and fading. */
void update_directional_actor_effect(DirectionalProjectileBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    EffectFrame frame;
    ObjectNodeHeader *owner_object;
    s32 direction_x;
    s32 direction_y;
    s32 target_tile;
    s32 tile_origin_x;
    s32 start_x;
    s32 tile_origin_y;
    s32 heading;
    s32 start_y;
    SpriteSourceEntry *launch_texture;
    s32 travel_x;
    s32 spread_angle;
    s32 target_tile_y;
    SpriteSourceEntry *flight_texture;
    void *flight_source;
    SpriteSourceEntry *hit_texture;
    void *hit_source;
    s32 step_limit;
    SpriteSourceEntry *burst_texture;
    void *burst_source;
    s32 spread_base;
    void *launch_source;
    s32 sprite_color;
    s32 angle_offset;
    s32 effect_flags;
    s32 target_y;
    s32 target_x_value;
    s32 state;
    s16 floor_height;
    s32 step_count;
    s32 coord;
    s16 height_offset;
    s32 direction_offset;
    s32 distance_fixed;
    s32 spread_decay;
    s32 accel_x;
    s32 distance_x;
    s32 motion_extent;
    void *target;
    s32 accel_y;
    s32 base_travel;
    s32 elapsed_steps;
    s32 distance_sum;
    s32 distance_y_abs;
    s32 covered_distance;
    s32 step_index;
    long sprite_or_step_x;
    s32 step_y;
    SpriteSourceEntry *trail_texture;
    s16 steps_left;
    s32 probe_y;
    s32 probe_x;
    u16 sprite_flags;
    ObjectPosition *burst_motion_x;
    ObjectPosition *burst_motion_y;
    ObjectPosition *trail_pos_z;
    SpriteFrameState *owner_visual;
    ObjectPosition *trail_pos_x;
    ObjectPosition *trail_pos_y;
    SpriteFrameState *owner_sprite;
    long sprite_work;
    SpriteFrameState *burst_sprite;
    SpriteFadeCountdownBody *particle;
    ObjectNodeHeader *object;
    ActorRecord *owner;
    s16 *direction_x_table;

    sprite_or_step_x = (long)sprite;

    direction_x_table = dir_step_x;
    owner = effect->spell.caster;
    state = effect->spell.phase;
    owner_sprite = NODE_HEADER(owner)->sprite;

    motion_extent = owner->facing >> 8;
    direction_offset = motion_extent & 0xE;
    direction_x = *(s16 *)((u8 *)direction_x_table + direction_offset);
    owner_object = NODE_HEADER(owner);
    sprite_work = *(s16 *)((u8 *)dir_step_y + direction_offset);
    direction_y = (s32) ((s16)sprite_work);
    switch (state) {
    case 0:
        if (*effect->spell.context & 0x80) {
            owner_visual = owner_object->sprite;
            if (resolve_record_orientation_or_fallback(owner_visual->source, owner_visual, &frame.launch, 0) == 0) {
                frame.launch.vy = 0;
                frame.launch.vx = 0;
                height_offset = 0;
                if (owner_sprite->flags & 0x8000) {
                    height_offset = -0x30;
                }
                frame.launch.vz = height_offset;
            }
            motion->x.v = (s32) (owner_object->position->x.v
                + (frame.launch.vx << 0x10));
            motion->y.v = (s32) (owner_object->position->y.v
                + (frame.launch.vy << 0x10));
            motion->z.v = (s32) (owner_object->position->z.v
                + (frame.launch.vz << 0x10));
            object = NODE_HEADER(effect);
            {
                SpriteFrameState *visual = (SpriteFrameState *)sprite_or_step_x;

                register_node(object, project_sprite_chain);
                visual->scale_y = 0x1000;
                visual->scale_x = 0x1000;
                launch_texture = &directional_spell_launch_sprite_frames;
                visual->frame_entry = launch_texture;
                launch_source = launch_texture->source;
                sprite_color = 0x808080;
                visual->color.word = sprite_color;
                visual->unk_04 = 0;
                visual->frame_ticks = 0;
                visual->tpage_abr = 0x20;
                visual->source = launch_source;
                sprite_color = visual->flags | 0xC;
                visual->flags = sprite_color;
            }
            target = scan_actor_along_heading(owner, owner_sprite->tile_x, owner_sprite->tile_y, owner->facing,
                (s16) (sprite_work = get_spell_range(5, launch_source)));
            owner->target = target;
            if (target == 0) {
                distance_sum = 0;
                step_y = 0;
                sprite_or_step_x = 0;
                while (distance_sum < get_spell_range(5)) {
                    tile_origin_x = (owner_sprite->tile_x + sprite_or_step_x) << 6;
                    distance_x = tile_origin_x + 0x20;
                    tile_origin_y = (owner_sprite->tile_y + step_y) << 6;
                    motion_extent = tile_origin_y + 0x20;
                    probe_y = (u16) motion_extent;
                    probe_x = (u16)distance_x;
                    if ((check_enabled_neighbor_height(probe_x, probe_y, (s16)sample_terrain_surface_height(probe_x, probe_y, -0x400),
                        owner->facing, (s32)(unsigned long)owner->target) << 0x10) != 0) {
                        break;
                    }
                    step_y += direction_y;
                    distance_sum += 1;
                    sprite_or_step_x += direction_x;
                }
                owner->target_tile_x = owner_sprite->tile_x + (direction_x * distance_sum);
                owner->target_tile_y = owner_sprite->tile_y + (direction_y * distance_sum);
            } else {
                object = NODE_HEADER(target);
                sprite_work = (long)object->sprite;
                if ((((SpriteFrameState *)sprite_work)->flags & 0x8000) && (((SpriteFrameState *)sprite_or_step_x)->flags & 0x8000)) {
                    apply_attack_power_and_element_effects(owner->target, 8, effect->spell.variant, 2,
                        (s32) owner->facing, owner, 2);
                    effect->spell.phase = 4;
                    return;
                }
                owner->target_tile_x = ((SpriteFrameState *)sprite_work)->tile_x;
                owner->target_tile_y = ((SpriteFrameState *)sprite_work)->tile_y;
            }
            target_tile = owner->target_tile_x;

            frame.target_x = (target_tile << 6) + 0x20;
            target_tile = owner->target_tile_y;

            frame.target_y = (target_tile << 6) + 0x20;
            if (owner->target == 0) {
                floor_height = (s16)sample_terrain_surface_height((u16) frame.target_x, (u16) frame.target_y,
                    (u16)owner_object->position->z.w.i - 0x30);
                frame.target_z.w.i = floor_height;
                if (floor_height >= 0x200) {
                    frame.target_z.w.i = (u16)owner_object->position->z.w.i;
                }
                frame.target_z.w.i -= 0x30;
            } else {
                frame.target_z.w.i = ((u16)((object->position)->z.w.i)) - 0x28;
            }
            target_x_value = frame.target_x;
            start_x = motion->x.w.i;
            target_y = frame.target_y;
            start_y = motion->y.w.i;
            distance_x = target_x_value - start_x;
            motion_extent = target_y - start_y;
            distance_sum = __builtin_abs(distance_x);
            distance_y_abs = __builtin_abs(motion_extent);
            if (distance_sum < distance_y_abs) {
                distance_sum = distance_y_abs;
            }
            covered_distance = 0;
            distance_fixed = distance_sum << 0x10;
            effect->steps_left = 0U;
            if (distance_fixed > 0) {
                do {
                    covered_distance += 0xD6666;
                    effect->steps_left = (u16) (effect->steps_left + 1);
                } while (covered_distance < distance_fixed);
            }
            distance_sum = 0;
            step_count = effect->steps_left;
            step_index = 1;
            if (step_count > 0) {
                step_limit = step_count;
                do {
                    distance_sum += step_index;
                } while (step_limit >= ++step_index);
            }
            base_travel = effect->steps_left * 0x66666;
            travel_x = direction_x * base_travel;
            accel_x = (s32) ((distance_x << 0x10) - travel_x) / distance_sum;
            effect->step_x = accel_x;
            base_travel = effect->steps_left * 0x66666;
            accel_y = (s32) ((s32) ((motion_extent << 0x10) - (direction_y * base_travel)) / distance_sum);
            effect->step_y = accel_y;
            effect->step_z = (s32) ((s32) ((s32) frame.target_z.v
                - motion->z.v) / distance_sum);
            motion->velocity_x.v = ((direction_x * 0x66666)
                + (effect->steps_left * effect->step_x));
            motion->velocity_y.v = ((direction_y * 0x66666)
                + (effect->steps_left * effect->step_y));
            motion->velocity_z.v =
                (effect->steps_left * ((s32)effect->step_z));
            effect->initial_steps = (u16) effect->steps_left;
            ((s32 (*)(s32, s32))play_sound_if_enabled)(0x300, accel_x);
            effect->spell.phase += 1;
            return;
        }
        return;
    case 1:
        distance_x = 0x14;
        trail_texture = (SpriteSourceEntry *)directional_effect_entries;
spawn_trail:
        object = allocate_list_node(0x312, &scene_object_list_anchor.next);
        if (object != 0) {
            sprite_work = (long)object->sprite;
            object->update_callback = update_sprite_fade_countdown_effect;
            frame.vel_x = 0 - ((motion_extent = rand()) & 0x1FF);
            frame.vel_z = 0;
            frame.vel_y = 0;
            frame.spec.vec_a = &frame.vel_x;
            frame.spec.vec_b = &frame.vel_x;
            elapsed_steps = effect->initial_steps - effect->steps_left;
            spread_decay = elapsed_steps * 8;
            spread_base = 0x300 - spread_decay;
            motion_extent = spread_base - (elapsed_steps << 5);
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
            heading = owner->facing;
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
            (object->position)->x.v =
                (s32) (motion->x.v + ((((motion_extent = rand()) & 0x1FF) - 0xFF) << 9));
            (object->position)->y.v =
                (s32) (motion->y.v + ((((motion_extent = rand()) & 0x1FF) - 0xFF) << 9));
            (object->position)->z.v =
                (s32) (motion->z.v + ((((motion_extent = rand()) & 0x1FF) - 0xFF) << 9));
            trail_pos_x = object->position;
            trail_pos_x->x.v = (s32) (trail_pos_x->x.v + ((frame.vel_x << 0xC) + (direction_x << 0x15)));
            trail_pos_y = object->position;
            trail_pos_y->y.v = (s32) (trail_pos_y->y.v + ((frame.vel_y << 0xC) + (direction_y << 0x15)));
            trail_pos_z = object->position;
            trail_pos_z->z.v = (s32) (trail_pos_z->z.v + (frame.vel_z << 0xC));
            (object->position)->velocity_x.v =
                ((s32) motion->velocity_x.v >> 3);
            (object->position)->velocity_y.v =
                ((s32) motion->velocity_y.v >> 3);
            (object->position)->velocity_z.v =
                ((s32) motion->velocity_z.v >> 3);
            {
                SpriteFrameState *trail_sprite = (SpriteFrameState *)sprite_work;

                trail_sprite->scale_y = 0x800;
                trail_sprite->scale_x = 0x800;
                trail_sprite->tpage_abr = 0x60;
                trail_sprite->frame_entry = trail_texture;
                trail_sprite->flags = (u16) (trail_sprite->flags | 0xC);
                trail_sprite->source = trail_texture->source;
                trail_sprite->unk_04 = 0;
                trail_sprite->frame_ticks = 0;
                trail_sprite->color.word = 0x808080;
            }
            particle->owner = effect;
            particle->delay_ticks = (s16) ((sprite_work = rand()) & 3);
            particle->phase = 0;
        }
        distance_x -= 1;
        if (distance_x < 0) {
            motion->velocity_x.v = (motion->velocity_x.v
                - effect->step_x);
            motion->velocity_y.v = (motion->velocity_y.v
                - effect->step_y);
            motion->velocity_z.v = (motion->velocity_z.v
                - ((s32)effect->step_z));
            motion->x.v = (s32) (motion->x.v
                + motion->velocity_x.v);
            motion->y.v = (s32) (motion->y.v
                + motion->velocity_y.v);
            motion->z.v = (s32) (motion->z.v
                + motion->velocity_z.v);
            {
                SpriteFrameState *visual = (SpriteFrameState *)sprite_or_step_x;

                advance_sprite_animation_and_textures(visual);
                sprite_flags = visual->flags;
                if (sprite_flags & 0x6000) {
                    visual->flags = (u16) (sprite_flags & 0x9FFF);
                    flight_texture = directional_sprite_entries;
                    visual->frame_entry = flight_texture;
                    flight_source = flight_texture->source;
                    visual->unk_04 = 0;
                    visual->frame_ticks = 0;
                    visual->source = flight_source;
                }
            }
            steps_left = effect->steps_left - 1;
            effect->steps_left = steps_left;
            coord = motion->x.w.i;
            if (coord < 0) {
                coord += 0x3F;
            }
            if (((coord >> 6) == owner->target_tile_x
                    && motion->y.w.i / 64 == owner->target_tile_y
                    && steps_left < 0)
                || effect->steps_left < -0x20) {
                if (owner->target == 0) {
                    effect->spell.phase = 3;
                    return;
                }
                {
                    SpriteFrameState *visual = (SpriteFrameState *)sprite_or_step_x;

                    hit_texture = (SpriteSourceEntry *)&D_800DEB70;
                    visual->frame_entry = hit_texture;
                    hit_source = hit_texture->source;
                    visual->unk_04 = 0;
                    visual->frame_ticks = 0;
                    visual->color.word = 0xC0C0C0;
                    visual->tpage_abr = 0x20;
                    visual->source = hit_source;
                }
                target_tile = owner->target_tile_x;

                motion->x.w.i = (s16) ((target_tile << 6) + 0x20);
                target_tile_y = owner->target_tile_y;
                motion->velocity_z.v = 0;
                motion->velocity_y.v = 0;
                motion->velocity_x.v = 0;
                motion->y.w.i = (s16) ((target_tile_y << 6) + 0x20);
                effect->spell.phase += 1;
                return;
            }
        } else {
            goto spawn_trail;
        }
        return;
    case 2: {
        SpriteFrameState *visual = (SpriteFrameState *)sprite_or_step_x;

        advance_sprite_animation_and_textures(visual);
        if (visual->flags & 0x6000) {
            if (owner->target != 0) {
                apply_attack_power_and_element_effects(owner->target, 0xA, effect->spell.variant, 2,
                    (s32) owner->facing, owner, 2);
                distance_x = 0x50;
                do {
                    object = allocate_list_node(0x312, &scene_object_list_anchor.next);
                    if (object != 0) {
                        burst_sprite = object->sprite;
                        object->update_callback = update_falling_damped_sprite_effect;
                        (object->position)->x.v =
                            (s32) (motion->x.v
                                + ((((sprite_work = rand()) & 0x3FF) - 0x1FF) << 0xD));
                        (object->position)->y.v =
                            (s32) (motion->y.v
                                + ((((sprite_work = rand()) & 0x3FF) - 0x1FF) << 0xD));
                        (object->position)->z.v =
                            (s32) (motion->z.v + ((((sprite_work = rand()) & 0x3FF) - 0x1FF) << 0xC));
                        burst_motion_x = object->position;
                        burst_motion_x->velocity_x.v = ((s32) (motion->x.v
                            - burst_motion_x->x.v) >> 3);
                        burst_motion_y = object->position;
                        burst_motion_y->velocity_y.v = ((s32) (motion->y.v
                            - burst_motion_y->y.v) >> 3);
                        (object->position)->velocity_z.v =
                            (0 - (((sprite_work = rand()) & 0x3FF) << 9));
                        burst_sprite->scale_y = 0x800;
                        burst_sprite->scale_x = 0x800;
                        burst_sprite->tpage_abr = 0x20;
                        burst_texture = (SpriteSourceEntry *)directional_effect_entries;
                        burst_sprite->frame_entry = burst_texture;
                        burst_sprite->flags = (u16) (burst_sprite->flags | 0xC);
                        burst_source = burst_texture->source;
                        burst_sprite->unk_04 = 0;
                        burst_sprite->frame_ticks = 0;
                        burst_sprite->color.word = 0x808080;
                        burst_sprite->source = burst_source;
                        particle = NODE_BODY(object);
                        particle->owner = effect;
                        particle->delay_ticks = (s16) ((motion_extent = rand()) & 3);
                    }
                    distance_x -= 1;
                } while (distance_x >= 0);
            }
            effect->spell.phase += 1;
            return;
        }
        return;
    }
    case 3: {
        SpriteFrameState *visual = (SpriteFrameState *)sprite_or_step_x;

        visual->color.word = (s32) (visual->color.word + 0xFFEFEFF0);
        if ((u8) visual->color.word == 0) {
            effect->spell.phase += 1;
            return;
        }
        return;
    }
    case 4:
        effect_flags = effect->child_flags;
        if (effect_flags & 0x8000) {
            effect->child_flags = effect_flags & 0xFFFF7FFF;
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
        object_flag_block.flags =
            (s32) (object_flag_block.flags | 0x8000);
        return;
    }
}

/* Move the effect, count down its timer, then fade its sprite to black. */
void update_sprite_fade_countdown_effect(SpriteFadeCountdownBody *effect_arg, ObjectPosition *motion, SpriteFrameState *sprite)
{
    SpriteFadeCountdownBody *effect = effect_arg;
    s16 state;
    s32 delta_y;
    s32 delta_z;
    s32 fade_step;
    u16 timer;
    u8 brightness;
    DirectionalProjectileBody *owner;

    owner = effect->owner;
    owner->child_flags |= 0x8000;

    delta_y = motion->velocity_y.v;
    delta_z = motion->velocity_z.v;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += delta_y;
    motion->z.v += delta_z;

    state = effect->phase;
    switch (state) {
    case 0:
        timer = effect->delay_ticks - 1;
        effect->delay_ticks = timer;
        if ((timer << 16) <= 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase++;
        }
        break;

    case 1:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & 0x6000) {
            sprite->unk_04 = 0;
            sprite->frame_ticks = 0;
        }

        fade_step = (rand() & 0xF) + 9;
        if (fade_step >= sprite->color.c.r) {
            sprite->color.word = 0;
            NODE_HEADER(effect)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }

        brightness = sprite->color.c.b - fade_step;
        sprite->color.c.b = brightness;
        sprite->color.c.g = brightness;
        sprite->color.c.r = brightness;
        break;
    }
}

/* cfail-repair: tf7-phase1-cache-v3 */

/* Advance motion with damping and downward acceleration, then count down or fade the effect. */
void update_falling_damped_sprite_effect(SpriteFadeCountdownBody *object, ObjectPosition *motion, SpriteFrameState *effect) {
    s16 state;
    object->owner->child_flags |= 0x8000;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v -= motion->velocity_x.v >> 3;
    motion->velocity_y.v -= motion->velocity_y.v >> 3;
    motion->velocity_z.v -= rand() * 4 + 0x4000;

    state = object->phase;
    switch (state) {
    case 0: {
        u16 ticks_left = object->delay_ticks - 1;
        object->delay_ticks = ticks_left;
        if ((ticks_left << 0x10) <= 0) {
            register_node(NODE_HEADER(object), project_sprite_chain);
            object->phase++;
        }
        return;
    }
    case 1:
        advance_sprite_animation_and_textures(effect);
        if (effect->flags & 0x6000) {
            effect->unk_04 = 0;
            effect->frame_ticks = 0;
        }
        {
            s32 fade_step = (rand() & 0xF) + 4;
            if (fade_step >= effect->color.c.r) {
                effect->color.word = 0;
                NODE_HEADER(object)->flags |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                return;
            } else {
                u8 fade_value = effect->color.c.b - fade_step;
                effect->color.c.b = fade_value;
                effect->color.c.g = fade_value;
                effect->color.c.r = fade_value;
            }
        }
        break;
    }
}
