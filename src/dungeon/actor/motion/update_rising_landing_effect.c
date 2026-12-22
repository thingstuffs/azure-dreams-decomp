#include "engine/scene.h"
#include "modules/dungeon_ovl_1852800.h"
#include "dungeon/effect/screen.h"
#include "shared/audio_commands.h"
/* Actor-relative motion effects, trailing particles, and rising and landing sprite sequences. */
#include "modules/dungeon_ovl_199c800.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/effect/sprite/landing_entries.h"
#include "shared/dungeon_sprite_data.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/system.h"

#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/data.h"

void update_directional_actor_effect(GrowingTargetSpellBody *body, ObjectPosition *output);

/* Converts the grid coordinate to units of 64 and adds random modulo 64. */
static __inline__ s32 jitter_coordinate_64(s32 grid, s32 random)
{
    return (grid << 6) + random % 64;
}

/*
 * Converts the grid coordinate to units of 64 and adds random modulo 32 plus a centered offset of
 * 16.
 */
static __inline__ s32 jitter_coordinate_32(s32 grid, s32 random)
{
    s32 scaled = grid << 6;
    s32 jitter = random % 32 + 16;

    return scaled + jitter;
}

/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */
void (*const dungeon_199c800_entry)(GrowingTargetSpellBody *, ObjectPosition *) = update_directional_actor_effect;

/* Updates a timed effect, spawns particles, and completes its owner's action. */
void update_directional_actor_effect(GrowingTargetSpellBody *body, ObjectPosition *position)
{
    SVECTOR offsets;
    ActorRecord *owner_data;
    ObjectNodeHeader *owner;
    ActorRecord *scene;
    ObjectNodeHeader *particle;
    SpriteFrameState *sprite;
    RisingLandingEffectBody *particle_data;
    s32 remaining;
    s32 height;
    s32 random_value;


    owner_data = body->spell.caster;
    body->ticks_left--;
    owner = NODE_HEADER(owner_data);

    switch (body->spell.phase) {
    case 0:
    ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
    position->x.v = owner->position->x.v;
    position->y.v = owner->position->y.v;
    position->z.v = owner->position->z.v;
    body->spell.phase++;

    /* fallthrough */
    case 1:
    if (!(*body->spell.context & 0x80)) {
        return;
    }

    scene = primary_actor_record;
    body->ticks_left = 10;
    scene->action_data.halves.high--;
    scene->tail.player.attack_spell_id = body->spell.spell_id;
    particle = allocate_list_node(0x312, &scene_object_list_anchor.next);
    if (particle != 0) {
        if (resolve_record_orientation_or_fallback(owner->sprite->source,
                          owner->sprite, &offsets, 0) == 0) {
            offsets.vx = offsets.vy = offsets.vz = 0;
        }
        particle_data = NODE_BODY(particle);
        particle->update_callback = update_homing_trail_particle;
        register_node(particle, project_sprite_chain);
        random_value = 0x00800000;
        sprite = particle->sprite;
        particle->position->x.v = position->x.v = owner->position->x.v + (offsets.vx << 16);
        particle->position->y.v = position->y.v = owner->position->y.v + (offsets.vy << 16);
        particle->position->z.v = position->z.v = owner->position->z.v + (offsets.vz << 16);
        sprite->scale_x = sprite->scale_y = 0x800;
        sprite->tpage_abr = 0x20;
        sprite->frame_entry = rising_sprite_entries;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->source = rising_sprite_entries->source;
        random_value |= 0x8080u;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = 0x808080;
        particle_data->owner = body;
        particle_data->state = 0;
    }
    body->spell.phase++;
    return;

    case 2:
    if (body->ticks_left > 0) {
        return;
    }
    if (read_sound_mode_blocking_status(4) != 2) {
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
    } else {
        play_sound_if_enabled(AUDIO_RESUME_CD);
    }
    body->ticks_left = 16;
    body->spell.phase++;
    return;

    case 3:
    if (body->ticks_left < 3) {
        height = sample_terrain_surface_height(view_reference_entity.x.w.i, view_reference_entity.y.w.i,
            view_reference_entity.z.w.i - 0x80);
        for (remaining = 1; remaining >= 0; remaining--) {
            particle = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (particle != 0) {
                s32 x_coord;
                ObjectPosition *position_x;
                ObjectPosition *position_y;
                u16 flags;
                u32 color;
                SpriteSourceEntry *sprite_template;

                particle->update_callback = move_sprite_until_animation_ends;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                particle_data = NODE_BODY(particle);
                random_value = rand();
                position_x = particle->position;
                position_x->x.w.i = jitter_coordinate_32(reference_tile_object.tile_x + dir_step_x[(s16)primary_actor_record->facing >> 9], random_value);
                random_value = rand();
                position_y = particle->position;
                position_y->y.w.i = jitter_coordinate_32(reference_tile_object.tile_y + dir_step_y[(s16)primary_actor_record->facing >> 9], random_value);
                sprite_template = 0;
                color = 0x00600000;
                sprite_template = countdown_sprite_entries;
                particle->position->z.w.i = height;
                sprite->scale_x = 0x1800;
                sprite->scale_y = 0x2000;
                sprite->tpage_abr = 0x60;
                sprite->frame_entry = countdown_sprite_entries;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->source = countdown_sprite_entries->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = 0x606060;
                particle_data->owner = body;
                particle_data->state = 0;
            }
        }

        for (remaining = 9; remaining >= 0; remaining--) {
            particle = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (particle != 0) {
                s32 x_coord;
                ObjectPosition *position_x;
                ObjectPosition *position_y;
                u16 flags;
                u32 color;
                SpriteSourceEntry *sprite_template;

                particle->update_callback = update_rising_landing_effect;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                particle_data = NODE_BODY(particle);
                random_value = rand();
                position_x = particle->position;
                position_x->x.w.i = jitter_coordinate_64(reference_tile_object.tile_x + dir_step_x[(s16)primary_actor_record->facing >> 9], random_value);
                random_value = rand();
                position_y = particle->position;
                position_y->y.w.i = jitter_coordinate_64(reference_tile_object.tile_y + dir_step_y[(s16)primary_actor_record->facing >> 9], random_value);
                particle->position->z.w.i = height - (rand() & 0x1F);
                sprite_template = 0;
                color = 0x00100000;
                particle->position->velocity_z.v =
                    -0x1A0000 - (rand() << 2);
                sprite->scale_x = sprite->scale_y = 0x800;
                sprite->tpage_abr = 0x20;
                flags = sprite->flags;
                sprite_template = directional_sprite_entries;
                sprite->frame_entry = sprite_template;
                flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->flags = flags;
                sprite->source = sprite_template->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = 0x101010;
                particle_data->owner = body;
                particle_data->state = 0;
            }
        }
    }
    if (body->ticks_left > 0) {
        return;
    }
    body->ticks_left = 32;
    body->spell.phase++;
    return;

    case 4:
    if (!(reference_tile_object.flags & SPRITE_OFFSCREEN) && body->ticks_left >= 0) {
        return;
    }
    if (((s16)body->child_flags) & 0x8000) {
        body->child_flags &= 0x7FFF;
        return;
    }
    apply_attack_power_and_element_effects(primary_actor_record->target, 8,
                  body->spell.variant, 10,
                  owner_data->facing, owner_data, 2);
    g_dungeon_status.active_actor = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    NODE_MARK_REMOVE(body);
    }
}


typedef struct Actor {
    GrowingTargetSpellBody *owner;
    u8 pad4[0x3C];
    s16 field40;
    s16 field42;
    u8 pad44[4];
    u16 counter;
    u8 pad4A[2];
    u16 state;
} Actor;

/* Advance the actor animation, move toward the entry position, and spawn trailing particles. */
void update_homing_trail_particle(Actor *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 remaining;
    s32 early_frames;
    u16 frame;
    SVECTOR entry_pos;
    u16 start_pos[3];

    actor->counter++;
    actor->owner->child_flags |= 0x8000;
    advance_sprite_animation_and_textures(sprite);
    start_pos[0] = position->x.w.i;
    start_pos[1] = position->y.w.i;
    start_pos[2] = position->z.w.i;

    switch ((s16)actor->state) {
    default:
        break;
    case 0:
        if ((s16)actor->counter < 8) {
            sprite->scale_y += 0x78;
            sprite->scale_x = sprite->scale_y;
        }
        if (resolve_record_orientation_or_fallback(reference_tile_object.source, &reference_tile_object, &entry_pos, 0) != 0) {
            position->x.v += (((entry_pos.vx + view_reference_entity.x.w.i) - (s16)position->x.w.i) << 14);
            position->y.v += (((entry_pos.vy + view_reference_entity.y.w.i) - (s16)position->y.w.i) << 14);
            position->z.v += (((entry_pos.vz + view_reference_entity.z.w.i) - (s16)position->z.w.i) << 14);
            position->z.v -= (rsin(((s16)actor->counter << 11) / 10) << 9);
        }
        if ((s16)actor->counter >= 10) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            actor->state++;
        }
        break;
    case 1:
        if (resolve_record_orientation_or_fallback(reference_tile_object.source, &reference_tile_object, &entry_pos, 0) != 0) {
            position->x.v += (((entry_pos.vx + view_reference_entity.x.w.i) - (s16)position->x.w.i) << 15);
            position->y.v += (((entry_pos.vy + view_reference_entity.y.w.i) - (s16)position->y.w.i) << 15);
            position->z.v += (((entry_pos.vz + view_reference_entity.z.w.i) - (s16)position->z.w.i) << 15);
        }
        if ((s16)actor->counter >= 0x12) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            sprite->scale_y += 0x50;
            sprite->scale_x = sprite->scale_y;
        }
        if ((s16)actor->counter >= 0x1C) {
            s32 global_flags;
            NODE_HEADER(actor)->flags |= NODE_REMOVE;
            global_flags = object_flag_block.flags;
            global_flags |= OBJECT_REMOVE_PENDING; actor->state++;
            object_flag_block.flags = global_flags;
        }
        break;
    }

    actor->field40 = ((actor->counter & 3) << 5) + 0x80;
    actor->field42 = (((s16)actor->counter >> 2) << 5) + 0x80;

    early_frames = (s16)actor->counter < 8;
    frame = actor->counter;
    if (early_frames) {
        sprite = (SpriteFrameState *)4;
    } else if ((u32)(frame - 8) < 5U) {
        sprite = (SpriteFrameState *)0xC;
    } else {
        sprite = (SpriteFrameState *)3;
    }

    remaining = (s32)sprite;
    if (remaining >= 0) {
        void (*particle_callback)() = move_sprite_until_animation_ends;
        SpriteSourceEntry *particle_data = &secondary_sprite;
        do {
            ObjectNodeHeader *spawn;
            spawn = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (spawn != 0) {
                s32 coord_magnitude;
                s32 x_offset;
                s32 z_jitter;
                void *data_word;
                GrowingTargetSpellBody *parent;
                SpriteFrameState *state;
                RisingLandingEffectBody *child;
                s32 target_y;
                s32 start_y;
                u16 start_y_bits;

                spawn->update_callback = particle_callback;
                register_node(spawn, project_sprite_chain);
                state = spawn->sprite;
                coord_magnitude = abs((s16)position->x.w.i - (s16)start_pos[0]);
                child = NODE_BODY(spawn);
                if (coord_magnitude == 0) {
                    coord_magnitude = 1;
                }
                x_offset = rand() % coord_magnitude;
                spawn->position->x.w.i = ((((s16)position->x.w.i + (s16)start_pos[0]) >> 1)
                    + x_offset - (coord_magnitude >> 1));
                target_y = (s16)position->y.w.i;
                start_y = (s16)start_pos[1];
                start_y_bits = start_pos[1];
                coord_magnitude = abs(target_y + start_y);
                if (coord_magnitude == 0) {
                    spawn->position->y.v = position->y.v;
                } else {
                    spawn->position->y.w.i =
                        (start_y_bits + ((target_y - start_y) * x_offset) / coord_magnitude);
                }
                spawn->position->x.v += (((rand() & 0x3FF) - 0x1FF) << 10);
                spawn->position->y.v += (((rand() & 0x3FF) - 0x1FF) << 10);
                z_jitter = rand();
                spawn->position->z.v = position->z.v + (((z_jitter & 0x3FF) - 0x1FF) << 10);
                state->scale_x = state->scale_y = 0x1800;
                state->tpage_abr = 0x60;
                state->frame_entry = particle_data;
                state->flags = state->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                data_word = particle_data->source;
                state->frame_index = 0;
                state->frame_ticks = 0;
                state->color.word = (0xC00000 | 0x6060);
                state->source = data_word;
                parent = actor->owner;
                child->state = 0;
                child->owner = parent;
            }
            remaining--;
        } while (remaining >= 0);
    }
}

/* Applies motion deltas, marks the primitive, and propagates status flags. */
void move_sprite_until_animation_ends(void *render_entry, ObjectPosition *motion_data, SpriteFrameState *sprite)
{
    RisingLandingEffectBody *particle = render_entry;
    s32 delta_y;
    s32 delta_z;
    GrowingTargetSpellBody *primitive;

    delta_y = motion_data->velocity_y.v;
    delta_z = motion_data->velocity_z.v;
    motion_data->x.v += motion_data->velocity_x.v;
    motion_data->y.v += delta_y;
    motion_data->z.v += delta_z;

    primitive = particle->owner;
    primitive->child_flags |= 0x8000;

    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(render_entry);
    }
}







/* Update a rising, expanding, and falling effect, spawning particles on landing. */
void update_rising_landing_effect(RisingLandingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    RisingLandingEffectBody *particle_work;
    s16 ground_height;
    s32 particle_index;
    void *particle_frames;
    s32 rise_random;
    s32 rise_velocity;
    s32 fall_random;
    s32 fall_velocity;
    u16 sprite_flags;
    void *sprite_frames;
    void *effect_data;
    SpriteFrameState *particle_sprite;
    GrowingTargetSpellBody *owner;
    ObjectNodeHeader *particle;

    owner = effect->owner;
    owner->child_flags |= 0x8000;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->flags &= ~SPRITE_ANIM_DONE;
    }
    advance_sprite_animation_and_textures(sprite);
    switch ((s16)effect->state) {
    case 0:
        motion->z.v = (s32) (motion->z.v
            + motion->velocity_z.v);
        rise_random = rand();
        rise_velocity = motion->velocity_z.v + 0x1A000;
        rise_velocity += rise_random >> 1;
        motion->velocity_z.v = rise_velocity;
        if ((u8) sprite->color.c.r < 0x40) {
            sprite->color.word += 0x40404;
        }
        if (motion->velocity_z.v > 0) {
            sprite->frame_entry = landing_sprite_entries;
            sprite_frames = landing_sprite_entries->source;
            sprite_flags = sprite->flags;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->scale_x = sprite->scale_y = 0x400;
            sprite->tpage_abr = 0;
            sprite->source = sprite_frames;
            sprite->flags = sprite_flags | SPRITE_FLIP_Y;
            effect->timer = (rand() & 3) + 4;
            effect->state++;
            return;
        }
        break;
    case 1:
        sprite->color.word = 0x606060;
        sprite->scale_x += 0xC8;
        sprite->scale_y += 0xC8;
        effect->timer--;
        if ((s16)effect->timer <= 0) {
            effect->state++;
            return;
        }
        break;
    case 2:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_entry = landing_sprite_entries;
            effect_data = landing_sprite_entries->source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->source = effect_data;
        }
        motion->z.v = (s32) (motion->z.v
            + motion->velocity_z.v);
        fall_random = rand();
        fall_velocity = motion->velocity_z.v + 0x1C000;
        fall_velocity += fall_random >> 1;
        motion->velocity_z.v = fall_velocity;
        if ((u8) sprite->color.c.r < 0x80) {
            sprite->color.word += 0x40404;
        }
        ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
            ((u16)view_reference_entity.z.w.i) - 0x80);
        if (motion->z.w.i >= (ground_height - 0x20)) {
            for (particle_index = 4; particle_index >= 0; particle_index--) {
                particle = allocate_list_node(0x312, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    particle->update_callback = move_sprite_until_animation_ends;
                    register_node(particle, project_sprite_chain);
                    particle_sprite = particle->sprite;
                    particle->position->x.v =
                        (s32) (motion->x.v + (((rand() & 0x3FF) - 0x1FF) << 0xA));
                    particle->position->y.v =
                        (s32) (motion->y.v + (((rand() & 0x3FF) - 0x1FF) << 0xA));
                    particle->position->z.v =
                        (s32) (motion->z.v + (((rand() & 0x3FF) - 0x1FF) << 0xA));
                    particle->position->velocity_x.v =
                        (((rand() & 0x3FF) - 0x1FF) << 0xA);
                    particle->position->velocity_y.v =
                        (((rand() & 0x3FF) - 0x1FF) << 0xA);
                    particle_work = NODE_BODY(particle);
                    particle->position->velocity_z.v =
                        (0 - ((rand() & 0x3FF) << 8));
                    particle_sprite->scale_x = particle_sprite->scale_y = 0xC00;
                    particle_sprite->tpage_abr = 0x20;
                    particle_sprite->frame_entry = homing_particle_sprite_entries;
                    particle_sprite->flags = particle_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                    particle_frames = homing_particle_sprite_entries[0].source;
                    particle_sprite->frame_index = 0;
                    particle_sprite->frame_ticks = 0;
                    particle_sprite->color.word = 0x00C06060;
                    particle_sprite->source = particle_frames;
                    effect_data = effect->owner;
                    particle_work->owner = effect_data;
                    particle_work->state = 0;
                }
            }
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
