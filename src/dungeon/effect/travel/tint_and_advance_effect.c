#include "dungeon/effect/shaded_quad_scratch.h"
#include "engine/graphics/sprite_list.h"
#include "shared/audio_commands.h"
#include "shared/dungeon_height_query.h"
/* Moving target effects, tint changes, radial sprite emission, and shaded point rendering. */
#include "modules/dungeon_ovl_18a0800.h"
#include "dungeon/effect/travel.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "sdk/libgpu.h"
#include "dungeon/actor/status.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/item.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/effect.h"
#include "dungeon/system.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/data.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/effect/screen.h"
#include "dungeon.h"
#include "shared/dungeon_moving_views.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/travel/jittered_spark.h"
#include "shared/game_work.h"

void (*const dungeon_18a0800_entry)(TrackingEffect *, ObjectPosition *, SpriteFrameState *) = update_accelerating_condition_projectile;



/* Updates a moving effect through initialization, target tracking, fading, and cleanup. */
void update_accelerating_condition_projectile(TrackingEffect *self, ObjectPosition *motion, SpriteFrameState *part)
{
    ActorRecord *owner;
    ObjectNodeHeader *owner_base;
    ObjectPosition *owner_motion;
    void *target;
    s32 state;
    s32 direction_step;
    s32 height_result;
    u32 height_offset;
    u32 target_height;
    s32 velocity;
    s32 position;
    s32 over_limit;
    s32 z_pos;
    s32 z_delta;
    s32 coord;
    ActorRecord *spawn_target;
    s32 cell_center_x;
    u32 red;
    u32 green;
    u32 blue;
    u32 color;
    s16 attach_offset[3];
    GpuRectBuffer texture_init;
    s32 next_x_velocity;
    s32 next_y_velocity;

    owner = self->spell.caster;
    state = self->spell.phase;
    owner_base = NODE_HEADER(owner);
    owner_motion = owner_base->position;
    switch (state) {
    case BLOCKABLE_SPELL_BEGIN:
        color = 0x00808080;
        part->color.word = color;
        part->scale_x = part->scale_y = 0x800;
        part->source = condition_projectile_sprite_source;
        self->direction = (owner->facing >> 9) & 7;
        texture_init.words[0] = 0x01000340;
        texture_init.words[1] = 0x00200020;
        draw_textured_ellipse(condition_projectile_ellipse_parameters, &texture_init.rect, 1, 0);
        self->spell.phase++;

    /* fallthrough */
    case BLOCKABLE_SPELL_AIM:
        if (get_sprite_attachment_vector(owner_base->sprite->source,
                          owner_base->sprite, attach_offset, 0) == 0) {
            if ((owner_base->sprite->flags & SPRITE_OFFSCREEN) == 0) {
                break;
            }
        }

        motion->x.w.i = owner_motion->x.w.i;
        motion->y.w.i = owner_motion->y.w.i;
        if (owner_base->sprite->flags & SPRITE_OFFSCREEN) {
            motion->z.w.i = (u16)owner_motion->z.w.i - 0x40;
        } else {
            motion->z.w.i = (u16)owner_motion->z.w.i + attach_offset[2];
        }

        if ((*self->spell.context & 0x80) == 0) {
            break;
        }
        if ((self->flags & 4) == 0) {
            register_node(NODE_HEADER(self), project_sprite_chain);
            part->tpage_abr = 0x20;
            part->color.c.r = part->color.c.g = part->color.c.b = 0x80;
            part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            self->flags |= 4;
        }

        if (owner->target != 0) {
            s16 x_step_direction;
            s32 owner_coord;
            s32 tile_distance;
            ObjectPosition *target_position;
            SpriteFrameState *owner_sprite;
            ActorRecord *target_actor;
            u8 target_type;
            u8 *height_table;
            u8 tile_coord;
            target_position = NODE_HEADER(owner->target)->position;
            self->target_x = target_position->x.w.i;
            self->target_y = target_position->y.w.i;
            height_table = entity_height_offsets;
            target_actor = owner->target;
            target_type = target_actor->species;
            height_offset = height_table[target_type];
            height_offset += 0x20;
            target_height = (u16)target_position->z.w.i;
            self->target_z = target_height - height_offset;

            x_step_direction = self->direction;
            owner_sprite = NODE_HEADER(owner)->sprite;
            tile_coord = owner_sprite->tile_x + dir_step_x[x_step_direction];
            self->current_tile.tile.x = tile_coord;
            self->previous_tile.tile.x = tile_coord;
            tile_coord = owner_sprite->tile_y + dir_step_y[self->direction];
            self->current_tile.tile.y = tile_coord;
            self->previous_tile.tile.y = tile_coord;
            owner_coord = owner->target_tile_x;
            z_pos = owner_sprite->tile_x;
            if (owner_coord == z_pos) {
                owner_coord = owner->target_tile_y;
                z_pos = owner_sprite->tile_y;
                tile_distance = owner_coord - z_pos;
            } else {
                tile_distance = owner_coord - z_pos;
            }
            if (tile_distance < 0) {
                tile_distance = -tile_distance;
            }
            self->tiles_left = tile_distance + 1;
        } else {
            self->tiles_left = 8;
            self->target_x = motion->x.w.i;
            self->target_y = motion->y.w.i;
            self->target_z = owner->ground_height - 0x50;
        }
        direction_step = dir_step_x[self->direction];
        motion->velocity_x.w.i = direction_step << 3;
        direction_step = dir_step_y[self->direction];
        motion->velocity_y.w.i = direction_step << 3;
        self->unk_1C = 0; self->spell.phase++;
        break;

    case BLOCKABLE_SPELL_TRAVEL:
        velocity = motion->velocity_x.v;
        position = motion->x.v;
        position += velocity;
        motion->x.v = position;
        next_x_velocity = motion->velocity_x.v;
        position = next_x_velocity >> 4;
        next_x_velocity += position;
        velocity = abs(next_x_velocity);
        position = 0x200000;
        over_limit = velocity > position;
        motion->velocity_x.v = next_x_velocity;
        if (over_limit) {
            position = -0x200000;
            if (next_x_velocity > 0) {
                position = 0x200000;
            }
            motion->velocity_x.v = position;
        }
        velocity = motion->velocity_y.v;
        position = motion->y.v;
        position += velocity;
        motion->y.v = position;
        next_y_velocity = motion->velocity_y.v;
        position = next_y_velocity >> 4;
        next_y_velocity += position;
        velocity = abs(next_y_velocity);
        position = 0x200000;
        over_limit = velocity > position;
        motion->velocity_y.v = next_y_velocity;
        if (over_limit) {
            position = -0x200000;
            if (next_y_velocity > 0) {
                position = 0x200000;
            }
            motion->velocity_y.v = position;
        }

        z_delta = self->target_z << 16;
        z_pos = motion->z.v;
        z_delta -= z_pos;
        z_delta >>= 3;
        z_pos += z_delta;
        motion->z.v = z_pos;
        create_effect_from_endpoints(motion, part);

        coord = motion->x.w.i / 64;
        self->current_tile.tile.x = coord;
        self->current_tile.tile.y = motion->y.w.i / 64;
        if (self->previous_tile.packed == self->current_tile.packed) {
            break;
        }

        if (owner->target != 0) {
            if (self->sound_played == 0) {
                if ((s16)get_byte_coordinate_chebyshev_distance((u8)self->current_tile.tile.x, (u8)self->current_tile.tile.y,
                                     (u8)owner->target_tile_x, (u8)owner->target_tile_y) < 5) {
                    self->sound_played = 1;
                    play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                }
            }
        }
        if (owner->target != 0 &&
            /* BYTES: Packed halfword comparison across adjacent target_tile_x/target_tile_y bytes. */
            *(s16 *)&owner->target_tile_x == self->current_tile.packed) {
            motion->x.w.i = self->target_x;
            motion->y.w.i = self->target_y;
            motion->z.w.i = self->target_z;
            self->spell.phase++;
            break;
        }

        coord = (u8)self->current_tile.tile.x;
        z_pos = self->tiles_left;
        z_pos -= 1;
        target = (u8)self->current_tile.tile.y;
        self->tiles_left = z_pos;
        z_pos <<= 16;
        self->previous_tile.tile.x = coord;
        self->previous_tile.tile.y = target;
        if (z_pos != 0) {
            cell_center_x = (((s32)self->current_tile.tile.x << 6) + 0x20) & 0xFFE0;
            height_result = check_left_tile_and_center_height(cell_center_x,
                tile_center((s32)self->current_tile.tile.y),
                motion->z.w.i);
            if ((s16)height_result == 0) {
                break;
            }
        }
        self->spell.phase = BLOCKABLE_SPELL_MISS;
        break;

    case BLOCKABLE_SPELL_IMPACT:
        spawn_target = owner->target;
        self->child = create_brightening_follower(self, motion, spawn_target->ground_height, spawn_target);
        if (self->child == 0) {
            break;
        }
        part->flags |= SPRITE_HIDDEN;
        self->spell.phase++;

    /* fallthrough */
    case BLOCKABLE_SPELL_APPLY:
        if ((self->child->flags & NODE_REMOVE) == 0) {
            break;
        }
        target = owner->target;
        if (target != 0) {
            apply_indexed_effect_condition(target, self->spell.variant, owner);
        }
        self->spell.phase = BLOCKABLE_SPELL_END;
        break;

    case BLOCKABLE_SPELL_MISS:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        z_delta = self->target_z << 16;
        z_pos = motion->z.v;
        z_delta -= z_pos;
        z_delta >>= 3;
        z_pos += z_delta;
        motion->z.v = z_pos;
        red = part->color.c.r;
        green = part->color.c.g;
        blue = part->color.c.b;
        part->color.c.r = red - (red >> 1);
        part->color.c.g = green - (green >> 1);
        part->color.c.b = blue - (blue >> 1);
        create_effect_from_endpoints(motion, part);
        if (part->color.c.r >= 2) {
            break;
        }
        self->spell.phase++;
        break;

    case BLOCKABLE_SPELL_END:
        if ((s16)tint_effect_update_count[0] == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(self);
        }
    }
    tint_effect_update_count[0] = 0;
}



/* Tint the object red, restore its color, and advance its motion. */
void tint_effect_and_advance_motion(BrighteningFollowerEffectBody *effect, ObjectPosition *motion) {
    ActorRecord *object;
    SpriteFrameState *sprite;

    tint_effect_update_count[0]++;

    switch ((s16)effect->state) {
    case 0:
        object = effect->target;
        object->flags1C |= ACTOR_NO_STATUS_TINT;
        effect->state++;

    /* fallthrough */
    case 1:
        sprite = NODE_HEADER(effect->target)->sprite;

        sprite->color.c.r++;
        if ((u32)(sprite->color.c.r & 0xFF) >= 0xC1U) {
            sprite->color.c.r = 0xC0;
        }

        sprite->color.c.g--;
        if ((u32)(sprite->color.c.g & 0xFF) < 0x40U) {
            sprite->color.c.g = 0x40;
        }

        sprite->color.c.b--;
        if ((u32)(sprite->color.c.b & 0xFF) < 0x40U) {
            sprite->color.c.b = 0x40;
        }

        if (tint_effect_phase_counts[0] < 14) {
            effect->state++;
        }
        break;
    case 2:
        sprite = NODE_HEADER(effect->target)->sprite;

        sprite->color.c.r -= 4;
        if ((u32)(sprite->color.c.r & 0xFF) < 0x80U) {
            sprite->color.c.r = 0x80;
        }

        sprite->color.c.g += 4;
        if ((u32)(sprite->color.c.g & 0xFF) >= 0x81U) {
            sprite->color.c.g = 0x80;
        }

        sprite->color.c.b += 4;
        if ((u32)(sprite->color.c.b & 0xFF) >= 0x81U) {
            sprite->color.c.b = 0x80;
        }

        if (tint_effect_phase_counts[0] == 0) {
            effect->target->flags1C &= ~0x10000000;
            NODE_MARK_REMOVE(effect);
        }
        break;
    }

    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += -0x80000;
    create_spark_burst_effect(motion);
    effect->particle_count++;
}

/* Creates an object, copies three values into its data, and initializes it. */
void *create_brightening_follower(TrackingEffect *parent, ObjectPosition *origin, s16 setup_value, ActorRecord *target) {
    ObjectPosition *target_values;
    ObjectNodeHeader *object;
    BrighteningFollowerEffectBody *body;

    object = allocate_list_node(2, &NODE_HEADER(parent)->next);
    if (object != NULL) {
        target_values = object->position;
        object->update_callback = tint_effect_and_advance_motion;
        target_values->x.w.i = origin->x.w.i;
        target_values->y.w.i = origin->y.w.i;
        target_values->z.w.i = origin->z.w.i;
        body = NODE_BODY(object);
        body->target = target;
        spawn_ring_effects(target_values, setup_value);
    }
    return object;
}

/* Advances counters and conditionally processes the target, propagating its status flag. */
void advance_sprite_every_other_tick(SparkBurstEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    u16 ticks = effect->animation_ticks;

    tint_effect_update_count[0] = tint_effect_update_count[0] + 1;
    if (ticks & 1) {
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_ENDED) {
            NODE_MARK_REMOVE(effect);
        }
    }
    effect->animation_ticks++;
}

/* Creates a visual node at the supplied coordinates with 16 evenly spaced radial effects. */
void *create_spark_burst_effect(ObjectPosition *source_coords)
{
    s16 angle;
    s32 effect_index;
    SpriteFrameState *part;
    ObjectPosition *coords;
    ObjectNodeHeader *node;

    node = allocate_flagged_object_node(0x202);
    if (node != 0) {
        node->update_callback = advance_sprite_every_other_tick;
        register_node(node, project_sprite_chain);
        coords = node->position;
        coords->x.w.i = source_coords->x.w.i;
        coords->y.w.i = source_coords->y.w.i;
        coords->z.w.i = source_coords->z.w.i;
        part = node->sprite;
        part->scale_x = part->scale_y = 0x1000;
        part->color.word = 0x808080;
        select_record_entry_and_value(part, spark_sprite_entries, 0);
        part->tpage_abr = 0x20;
        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        angle = (s16)rand();
        for (effect_index = 0; effect_index < 0x10; effect_index++) {
            create_spark_effect(coords, angle, 0x10, 1);
            angle += 0x100;
        }
    }
    return node;
}

/* Advance an effect through its delay, motion, brightness changes, and periodic emissions. */
void advance_rising_fading_emitter(RisingFadingEmitterBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 state;
    s32 wave_value;
    u16 frame_count;

    tint_effect_update_count[0]++;
    state = effect->state;
    if (state != 2) {
        if (state == 0) {
            effect->initial_delay--;
            if ((s16)effect->initial_delay > 0) {
                return;
            }
            effect->state++;
        }
        frame_count = ++effect->frame_count;
        if ((s16)frame_count >= 0x41) {
            effect->state = 2;
        }
    } else {
        sprite->color.word += 0xFFFBFBFC;
        if (sprite->color.c.r < 4) {
            tint_effect_phase_counts[0]--;
            (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
    }
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += 0x10000;
    if (motion->z.w.i > effect->height_limit)
        motion->z.w.i = effect->height_limit;
    wave_value = rsin((s16)effect->frame_count << 6);
    sprite->color.word += 0x20202;
    sprite->scale_y -= wave_value >> 5;
    if (sprite->color.c.r >= 0x41)
        sprite->color.word = 0x404040;
    advance_sprite_animation_and_textures(sprite);
    if (!(effect->frame_count & 0x1F))
        create_tinted_travel_sprite(motion, effect->height_limit, effect->effect_value);
    if (!(effect->frame_count & 3))
        create_spark_effect(motion, (effect->effect_value << 24) >> 16, 0x10, 0);
}


/* Spawns sixteen effects in a ring around the source position. */
void *spawn_ring_effects(ObjectPosition *source_pos, s16 effect_param) {
    register ObjectPosition *origin = source_pos;
    register s16 state_param = effect_param;
    register s32 effect_index = 0;
    void (*callback)(RisingFadingEmitterBody *, ObjectPosition *, SpriteFrameState *) = advance_rising_fading_emitter;
    register u16 *counter_page = (u16 *)0x80020000;
    register s32 component_offset = -0x400;
    register ObjectNodeHeader *effect;
    ObjectPosition *position;
    register s32 angle;
    s32 value;
    register SpriteFrameState *component;

    do {
        effect = allocate_flagged_object_node(0x202);
        if (effect != NULL) {
            effect->update_callback = callback;
            register_node(effect, draw_linked_sprites_clipped);
            angle = effect_index << 8;
            position = effect->position;
            value = (u16)origin->x.w.i + (rcos(angle) >> 7);
            position->x.w.i = value;
            value = (u16)origin->y.w.i + (rsin(angle) >> 7);
            position->y.w.i = value;
            position->z.w.i =
                origin->z.w.i - 0x100;
            component = effect->sprite;
            component->scale_x = 0x800;
            component->scale_y = 0x1CCC;
            component->color.word = 0;
            select_record_entry_and_value(component, tinted_travel_sprite_data, 0);
            value = counter_page[0x57CC / 2];
            source_pos = NODE_BODY(effect);
            component->angle_x = 0x400;
            component->angle_y = component_offset;
            ((RisingFadingEmitterBody *)source_pos)->effect_value = effect_index;
            ((RisingFadingEmitterBody *)source_pos)->height_limit = state_param;
            ((RisingFadingEmitterBody *)source_pos)->initial_delay = (s16)(effect_index * 2);
            value += 1;
            counter_page[0x57CC / 2] = value;
        }
        effect_index += 1;
        component_offset += 0x100;
    } while (effect_index < 0x10);
    return effect;
}


/* Moves and fades an effect, marking it inactive when its brightness falls below the cutoff. */
void move_and_fade_effect(TravelSpriteEffectBody *effect, ObjectPosition *position_data, SpriteFrameState *visual_data) {
    u16 decay_value;
    u8 brightness;
    s32 angle;

    angle = effect->direction_index << 8;
    tint_effect_update_count[0] = tint_effect_update_count[0] + 1;
    position_data->x.v += rcos(angle) * 8;
    position_data->y.v = position_data->y.v + (rsin(effect->direction_index << 8) * 8);
    brightness = visual_data->color.c.b - 2;
    visual_data->color.c.r = visual_data->color.c.g = visual_data->color.c.b = brightness;
    if ((u32)(brightness & 0xFF) < 0x20U) {
        tint_effect_phase_counts[0] = (s16)((u16)tint_effect_phase_counts[0] - 1);
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    decay_value = visual_data->scale_y;
    visual_data->scale_y = decay_value - (decay_value >> 7);
    visual_data->scale_x += 8;
}

/* Creates a render object at the supplied position and initializes its effect state. */
void *create_tinted_travel_sprite(ObjectPosition *source_pos, s16 effect_param, s16 size)
{
    s32 signed_size;
    s32 render_code;
    u16 object_count;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    TravelSpriteEffectBody *effect_state;

    object = allocate_flagged_object_node(0x202);
    if (object != 0) {
        object->update_callback = move_and_fade_effect;
        register_node(object, draw_linked_sprites_clipped);
        position = object->position;
        position->x.w.i = source_pos->x.w.i;
        position->y.w.i = source_pos->y.w.i;
        position->z.w.i = source_pos->z.w.i;
        render_state = object->sprite;
        render_state->color.word = 0x808080;
        render_state->scale_x = 0x400;
        render_state->scale_y = 0x1CCC;
        select_record_entry_and_value(render_state, tinted_travel_sprite_data, 0);
        signed_size = size;
        render_state->angle_y = (signed_size << 8) - 0x400;
        render_code = 0x60;
        effect_state = NODE_BODY(object);
        render_state->tpage_abr = render_code;
        object_count = (*(u16 *)tint_effect_phase_counts);
        render_state->angle_x = 0x400;
        effect_state->direction_index = size;
        effect_state->height_limit = effect_param;
        effect_state->double_direction_index = signed_size * 2;
        tint_effect_phase_counts[0] = object_count + 1;
    }
    return object;
}

/* Updates effect motion and marks it inactive when its lifetime or owner expires. */
void update_spark_effect(JitteredSparkEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 y_step;
    s32 z_velocity;
    s32 z_position;
    s32 z_velocity_copy;
    s32 y_motion;
    s32 x_direction;
    s32 y_direction;
    u16 x;
    u16 y;
    s16 probe_z;
    u16 counter;
    u16 *counter_ptr;

    counter_ptr = tint_effect_update_count;
    x = motion->x.w.i;
    counter = counter_ptr[0];
    probe_z = motion->z.w.i;
    y = motion->y.w.i;
    counter++;
    probe_z -= 2;
    counter_ptr[0] = counter;
    if (motion->z.w.i <
        sample_terrain_surface_height(x, y, probe_z)) {
        if (effect->spawn_mode == 0) {
            x_direction = rcos(effect->heading);
            motion->x.v = (s32)(motion->x.v +
                (((s32)(x_direction * effect->remaining_steps) >> 4) +
                 (rand() & 0xFFFF)));

            y_direction = rsin(effect->heading);
            y_step = ((y_direction * effect->remaining_steps) >> 4) +
                       (rand() & 0xFFFF);
            motion->y.v += y_step;

            z_velocity_copy = rand();
            motion->z.v = (s32)(motion->z.v +
                (-0x20000 - (z_velocity_copy & 0xFFF)));
        } else {
            motion->x.v = (s32)(motion->x.v +
                rcos(effect->heading) *
                effect->remaining_steps * 8);
            y_motion = rsin(effect->heading) *
                      effect->remaining_steps;
            z_velocity = motion->velocity_z.v;
            z_position = motion->z.v;
            motion->z.v = z_position + z_velocity;
            motion->velocity_z.v += 0x6000;
            motion->y.v += y_motion * 8;
        }
    }

    effect->remaining_steps--;
    if ((s16)effect->remaining_steps <= 0 ||
        (sprite->flags & SPRITE_OFFSCREEN)) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}



/* Queue projected point primitives from a linked list into the ordering table. */
s32 queue_projected_point_primitives(JitteredSparkEffectBody *node_data, ObjectPosition *position, SpriteFrameState *sprite) {
    GpuContext *render_state;
    void *packet_cursor;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GpuContext **render_slot = &g_game_work.draw_buffer;
    ProjectedPointPacket *packet;

    render_state = *render_slot;
    packet_cursor = render_state->packetCursor;
    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_cursor;
    for (;;) {
        ObjectNodeHeader *next_node;
        u16 coord = position->x.w.i;
        scratch->position.vx = coord;
        coord = position->y.w.i;
        scratch->position.vy = coord;
        scratch->position.vz = position->z.w.i;
        packet = scratch->packet_cursor;
        scratch->packet_cursor = packet + 1;
        scratch->sort_depth = RotTransPers(
            &scratch->position, &packet->xy, &scratch->depth_cue, &scratch->gte_flag);
        if (scratch->sort_depth < 0x1E0) {
            DR_MODE *mode;
            s32 color = sprite->color.word;
            setlen(packet, 2);
            packet->color.word = color;
            packet->color.c.code = 0x6A;
            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);
            mode = scratch->packet_cursor;
            scratch->packet_cursor = mode + 1;
            SetDrawMode(mode, 0, 0, GetTPage(0, 1, 0, 0) & 0xFFFF, 0);
            addPrim(&scratch->ordering_table[scratch->sort_depth], mode);
        }
        next_node = NODE_HEADER(node_data)->chain_next;
        if (next_node == NULL) {
            (*render_slot)->packetCursor =
                scratch->packet_cursor;
            return 0;
        }
        node_data = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/* Allocates a node, copies or jitters its source values, and initializes its fields. */
void create_spark_effect(ObjectPosition *origin, s16 field_1a, s16 field_1c, s16 spawn_mode) {
    ObjectNodeHeader *node;

    node = allocate_flagged_object_node(0x202);
    if (node != 0) {
        ObjectPosition *payload;
        s32 value_0a;
        JitteredSparkEffectBody *fields;
        s32 mode_test;

        node->update_callback = update_spark_effect;
        register_node(node, queue_projected_point_primitives);
        mode_test = spawn_mode << 0x10;
        payload = node->position;


        if (mode_test == 0) {
            payload->x.w.i =
                (((u16)origin->x.w.i + (rand() & 0x1F)) - 0x10);
            payload->y.w.i =
                (((u16)origin->y.w.i + (rand() & 0x1F)) - 0x10);
            value_0a = (u16)origin->z.w.i - 0x50;
        } else {
            payload->x.w.i = origin->x.w.i;
            payload->y.w.i = origin->y.w.i;
            value_0a = (u16)origin->z.w.i;
        }
        payload->z.w.i = value_0a;
        node->sprite->color.c.r = 0xF0;
        fields = NODE_BODY(node);

        fields->heading = field_1a;
        fields->remaining_steps = field_1c;
        fields->spawn_mode = spawn_mode;
    }
}

/* Fade the effect color and set completion flags when red falls below eight. */
void fade_effect_color_below_eight(void *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 red;
    u8 green;
    u8 blue;

    tint_effect_update_count[0]++;

    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 3);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 3);
    sprite->color.c.b = blue - (blue >> 3);

    if (sprite->color.c.r < 8) {
        NODE_MARK_REMOVE(effect);
    }
}


/* Creates an object with initial values, endpoint differences, and copied settings. */
void *create_effect_from_endpoints(ObjectPosition *endpoints, SpriteFrameState *source_sprite) {
    ObjectPosition *transition;
    ObjectNodeHeader *object;
    SpriteFrameState *object_settings;

    object = allocate_flagged_object_node(0x202);
    if (object != 0) {
        object->update_callback = fade_effect_color_below_eight;
        register_node(object, draw_linked_segment_aligned_quads);
        transition = object->position;
        transition->x.w.i = endpoints->x.w.i;
        transition->y.w.i = endpoints->y.w.i;
        transition->z.w.i = endpoints->z.w.i;
        transition->velocity_x.w.i = endpoints->x.w.i - endpoints->velocity_x.w.i;
        transition->velocity_y.w.i = endpoints->y.w.i - endpoints->velocity_y.w.i;
        transition->velocity_z.w.i = endpoints->z.w.i - endpoints->velocity_z.w.i;
        object_settings = object->sprite;
        object_settings->scale_x = source_sprite->scale_x;
        object_settings->scale_y = source_sprite->scale_y;
        object_settings->color.word = source_sprite->color.word;
        object_settings->source = source_sprite->source;
        object_settings->flags = source_sprite->flags;
    }
    return object;
}


/* Unless the target's own effect triggers, sets one status slot to a value from packedValue and shows dungeon_wind_reflect_gained_tail_message. */
void apply_indexed_effect_condition(ActorRecord *target, u8 packedValue, ActorRecord *owner_context) {
    if (try_trigger_target_record_effect(target, 1, owner_context) == 0) {
        s32 valueGroupIndex = packedValue >> 2;
        valueGroupIndex += 2;
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero misreports slot 0 as failure and -1 as success.
         * Slot-0 success loses its message; rejected insertion prints success.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if ((set_or_clear_actor_status_slot(target, 0x15, valueGroupIndex) << 16) != 0) {
            adjust_source_value_and_finalize(target, dungeon_wind_reflect_gained_tail_message);
        }
    }
}
