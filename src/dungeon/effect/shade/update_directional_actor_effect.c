#include "shared/audio_commands.h"
/* Three-way target effects, arcing sprites, orbiting particles, and target tint and damage. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/shade/update_directional_actor_effect.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_status.h"

/* Computes two orientation angles from the difference between the supplied positions and sets the
   third angle to zero. */
void compute_direction_angles_between_points(s16 start_x, s16 start_y, s16 start_z, s16 end_x, s16 end_y,
                   s16 end_z, s16 *angles)
{
    PositionDelta delta;
    s32 divisor;

    delta.x = end_x - start_x;
    delta.y = end_y - start_y;
    delta.z = end_z - start_z;

    divisor = delta.z;
    if (divisor == 0) {
        divisor = 1;
    }
    angles[0] = -ratan2(delta.y, divisor);

    divisor = SquareRoot0(delta.y * delta.y + delta.z * delta.z);
    if (divisor == 0) {
        divisor = 1;
    }
    angles[1] = ratan2(delta.x, divisor);
    angles[2] = 0;
}

/* Follows the source sprite until released, arcs toward the actor, then expands and brightens before
   removal. */
void update_homing_arc_and_brighten_effect(EffectAndInitializeSpriteBody *effect, Row_8194C8F0_S_800240F0_2 *motion, void *sprite_arg)
{
    Row_8194C8F0_S_800240F0_4 *sprite = sprite_arg;
    SVECTOR offset;
    s32 state;

    state = (s16)effect->phase;
    switch (state) {
    case 0:
        register_node((u8 *)effect - 0x20, project_sprite_chain);
        effect->phase = effect->phase + 1;
                        /* fall through */

    case 1:
    {
        Row_8194C8F0_S_800240F0_1 *source;
        source = ((Row_8194C8F0_S_800240F0_6 *)(effect->source_node))->unk_0C;
        if ((source->unk_14 & 0x8000) ||
            resolve_record_orientation_or_fallback(source->unk_08, source, &offset, 0) != 0) {
            Row_8194C8F0_S_800240F0_3 *position;
            u16 source_z;

            position = ((Row_8194C8F0_S_800240F0_6 *)(effect->source_node))->unk_08;
            motion->unk_00.w.i = position->unk_00.w.i;
            motion->unk_04.w.i = position->unk_04.w.i;
            source_z = position->unk_0A;
            motion->unk_08.w.i = source_z;

            if (!(source->unk_14 & 0x8000)) {
                u16 offset_z;

                motion->unk_00.w.i += offset.vx;
                motion->unk_04.w.i += offset.vy;
                offset_z = motion->unk_08.w.i + offset.vz;
                motion->unk_08.w.i = offset_z;
            } else {
                motion->unk_08.w.i = source_z - 0x20;
            }
        }
    }

        if (((Row_8194C8F0_S_800240F0_7 *)(effect->spell_context))->unk_00 & 0x80) {
            u16 travel_frames;

            travel_frames = 10;
            effect->unk_10 = travel_frames;
            effect->phase += 1;
        }
        break;

    case 2:
    {
        u16 scale;
        scale = sprite->unk_1E + 0x200;
        sprite->unk_1E = scale;
        sprite->unk_1C = scale;
    }
        {
            Row_8194C8F0_S_800240F0_3 *position;
            position = ((Row_8194C8F0_S_800240F0_8 *)(effect->target_node))->unk_08;
            motion->unk_0C = position->unk_00.v;
            motion->unk_10 = position->unk_04.v;
        }
        motion->unk_14 = (primary_actor_record->ground_height - 0x50) << 16;

        {
            s32 angle_index;
            angle_index = (g_game_work.view.camera_rotation.parts.viewAngle + primary_actor_record->facing + 0x100) >> 7;
            if (resolve_record_orientation_or_fallback(*(void **)((angle_index & 0x1C) + (long)actor_direction_sprites),
                              ((&reference_tile_object)), &offset, 0) != 0) {
                motion->unk_0C += offset.vx << 16;
                motion->unk_10 += offset.vy << 16;
                motion->unk_14 += offset.vz << 16;
            }
        }

        motion->unk_00.v +=
            (motion->unk_0C - motion->unk_00.v) /
            (s16)effect->unk_10;
        motion->unk_04.v +=
            (motion->unk_10 - motion->unk_04.v) /
            (s16)effect->unk_10;
        motion->unk_08.v +=
            (motion->unk_14 - motion->unk_08.v) /
                (s16)effect->unk_10 -
            (rsin((s16)effect->unk_10 * 0xAA) << 7);
        {
            u16 frames_left;
            frames_left = effect->unk_10 - 1;
            effect->unk_10 = frames_left;
            if ((s16)frames_left > 0) {
                break;
            }
        }

        motion->unk_00.v = motion->unk_0C;
        motion->unk_04.v = motion->unk_10;
        motion->unk_08.v = motion->unk_14;
        effect->unk_10 = state;
        effect->phase += 1;
        break;

    case 3:
    {
        u16 scale;
        u8 brightness;
        scale = sprite->unk_1E + 0x200;
        brightness = sprite->unk_0E + 8;
        sprite->unk_1E = scale;
        sprite->unk_1C = scale;
        sprite->unk_0E = brightness;
        sprite->unk_0D = brightness;
        sprite->unk_0C = brightness;
    }
        {
            u16 frames_left;
            frames_left = effect->unk_10 - 1;
            effect->unk_10 = frames_left;
            if ((s16)frames_left > 0) {
                break;
            }
        }

        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    effect->unk_12 = effect->unk_12 + 1;
}

/* Creates a gray sprite with the supplied image and installs the callback that follows its source and
   arcs to the actor. */
void allocate_effect_and_initialize_sprite(ObjectNodeHeader *effect_data, u16 *effect_param, void *render_param)
{
    int color;
    ObjectNodeHeader *effect;
    EffectAndInitializeSpriteBody *state;
    SpriteFrameState *sprite;
    effect = allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (effect != 0) {
        effect->update_callback = &D_800240F0;
        color = 0x80;
        state = NODE_BODY(effect);
        state->phase = 0;
        *((s16 *) (((s8 *) state) + 0xE)) = 0;
        state->source_node = effect_data;
        state->target_node = &scene_object_list_anchor.next;
        state->spell_context = effect_param;
        sprite = effect->sprite;
        sprite->color.c.b = color;
        sprite->color.c.g = color;
        sprite->color.c.r = color;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->clut = 0x7E00;
        sprite->source = render_param;
        sprite->tpage_abr = (u16) (sprite->tpage_abr | 0x20);
        sprite->flags = (u16) (sprite->flags | 0x10C);
    }
}

/* Orbits a sprite around its saved position through a transform while rotating, shrinking, and fading
   it to removal. */
void update_circling_offset_effect(TexturedOffsetObjectBody *effect, void *position_arg, SpriteFrameState *sprite) {
    Row_8194CD5C_S_8002455C_2 *position = position_arg;
    Row_8194CD5C_InputVector local_offset;
    Row_8194CD5C_OutputVector rotated_offset;
    s32 y_product;
    u16 scale;
    u8 brightness;
    ThreeWayTargetSpellBody *counter_state;

    counter_state = effect->owner;
    counter_state->active_children = (u16) (counter_state->active_children + 1);
    effect->angle = effect->angle + 0x100;
    position->unk_00.v = (s32) position->unk_0C;
    position->unk_04.v = (s32) position->unk_10;
    position->unk_08.v = (s32) position->unk_14;
    local_offset.x = (s16) ((s32) ((rsin(effect->angle)
        >> 4) * effect->radius) >> 8);
    y_product = (rcos(effect->angle) >> 4) * effect->radius;
    local_offset.z = 0;
    local_offset.y = (s16) (y_product >> 8);
    PushMatrix();
    ApplyMatrixSV(&effect->transform, &local_offset, &rotated_offset);
    PopMatrix();
    position->unk_00.w.i = (u16) (position->unk_00.w.i + rotated_offset.x);
    position->unk_04.w.i = (u16) (position->unk_04.w.i + rotated_offset.y);
    position->unk_08.w.i = (u16) (position->unk_08.w.i + rotated_offset.z);
    if (effect->unk_30 != 0) {
        effect->unk_30 = 0U;
    }
    brightness = sprite->color.c.b - 8;
    sprite->color.c.b = brightness;
    sprite->color.c.g = brightness;
    sprite->color.c.r = brightness;
    if (!(brightness & 0xFF) || (scale = sprite->scale_y - 0x100,
        sprite->scale_y = scale, sprite->scale_x = scale,
        sprite->angle_z = effect->angle, advance_sprite_animation_and_textures(sprite),
        ((sprite->flags & 0x6000) != 0))) {
        (NODE_HEADER(effect)->flags) = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a gray sprite at a rotated radial offset using the source's saved position and transform. */
void create_textured_offset_object(EffectWithEndpointsBody *source_object)
{
    SVECTOR local_offset;
    SVECTOR world_offset;
    s16 scale_component;
    s32 value;
    s32 word_x;
    s32 word_y;
    s32 word_z;
    u16 offset_length;
    u16 offset_angle;
    s32 *link;
    EffectWithEndpointsBody *source = source_object;
    ObjectNodeHeader *object;
    TexturedOffsetObjectBody *data;
    SpriteFrameState *primitive;
    ObjectPosition *primitive_2;
    s32 angle_or_zero;

    object = allocate_flagged_object_node(0x212);
    if (object != NULL) {
        link = D_8002455C;
        (object->update_callback) = link;
        data = NODE_BODY(object);
        data->owner = source->owner;
        data->transform = source->transform;
        data->source_offset = source->source_offset;

        offset_length = (u16)source->angle;
        angle_or_zero = 0;
        data->radius = offset_length;
        offset_angle = (u16)source->phase;
        data->unk_30 = 1;
        data->angle = offset_angle;

        primitive = object->sprite;
        primitive->color.c.b = 0x40;
        primitive->color.c.g = 0x40;
        primitive->color.c.r = 0x40;
        select_record_entry_and_value(primitive, spark_sprite_entries, angle_or_zero);

        value = 0x2000;
        primitive->scale_y = value;
        primitive->scale_x = value;
        scale_component = data->unk_24;
        primitive->angle_x = scale_component >> 12;
        scale_component = data->unk_26;
        primitive->angle_y = scale_component >> 12;
        angle_or_zero = (u16)data->angle;
        primitive->tpage_abr |= 0x20;
        primitive->flags |= 0xC;
        primitive->angle_z = angle_or_zero;
        register_node(object, project_sprite_chain);

        primitive_2 = object->position;
        word_x = source->pos_x;
        primitive_2->velocity_x.v = word_x;
        primitive_2->x.v = word_x;
        word_y = source->pos_y;
        primitive_2->velocity_y.v = word_y;
        primitive_2->y.v = word_y;
        word_z = source->pos_z;
        primitive_2->velocity_z.v = word_z;
        primitive_2->z.v = word_z;

        local_offset.vx = ((rsin(data->angle) >> 4) *
            data->radius) >> 8;
        local_offset.vy = ((rcos(data->angle) >> 4) *
            data->radius) >> 8;
        local_offset.vz = 0;
        PushMatrix();
        ApplyMatrixSV(&data->transform, &local_offset, &world_offset);
        PopMatrix();

        primitive_2->x.w.i = (u16)((u16)(primitive_2->x.w.i) + (world_offset.vx));
        primitive_2->y.w.i = (u16)((u16)(primitive_2->y.w.i) + (world_offset.vy));
        primitive_2->z.w.i = (u16)((u16)(primitive_2->z.w.i) + (world_offset.vz));
    }
}

/* Advances an effect along its saved travel steps and emits textured orbiting sprites until its step
   counter reaches nine. */
void update_textured_offset_effect(EffectWithEndpointsBody *object) {
    s16 next_tick;
    s32 velocity_y;
    s32 velocity_z;
    s32 position_y;
    ThreeWayTargetSpellBody *state;

    state = object->owner;
    state->active_children = state->active_children + 1;
    object->angle = ((u32)rsin(object->ticks << 8)) >> 6;
    velocity_y = object->step_y;
    object->pos_x += object->step_x;
    position_y = object->pos_y;
    velocity_z = object->step_z;
    object->pos_y = position_y + velocity_y;
    object->pos_z += velocity_z;
    create_textured_offset_object(object);
    next_tick = (s16)object->ticks + 1;
    object->ticks = next_tick;
    if (next_tick >= 9) {
        (NODE_HEADER(object)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates an effect with saved endpoints, one-eighth travel steps, a phase setting, and copied
   transform data. */
void allocate_effect_with_endpoints(ThreeWayTargetSpellBody *object_value, ObjectPosition *start_pos, ObjectPosition *end_pos, s16 setting, Row_8194D1E4_FourWords params_a,
    Row_8194D1E4_FourWords params_b, Row_8194D1E4_Packed8 packed_params) {
    s32 start_x;
    s32 start_y;
    s32 start_z;
    s32 word_0;
    s32 word_1;
    s32 word_2;
    s32 word_3;
    EffectWithEndpointsBody *state;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        state = NODE_BODY(object);
        (object->update_callback) = &D_80024918;
        state->owner = object_value;
        state->ticks = 0;
        state->phase = setting;
        start_x = start_pos->x.v;
        state->start_x = start_x;
        state->pos_x = start_x;
        start_y = start_pos->y.v;
        state->start_y = start_y;
        state->pos_y = start_y;
        start_z = start_pos->z.v;
        state->start_z = start_z;
        state->pos_z = start_z;
        state->end_x = end_pos->x.v;
        state->end_y = end_pos->y.v;
        state->end_z = end_pos->z.v;
        state->step_x = (s32) ((s32) (end_pos->x.v - start_pos->x.v)
            >> 3);
        state->step_y = (s32) ((s32) (end_pos->y.v - start_pos->y.v)
            >> 3);
        state->step_z = (s32) ((s32) (end_pos->z.v - start_pos->z.v)
            >> 3);
        word_0 = params_a.words[0];
        word_1 = params_a.words[1];
        word_2 = params_a.words[2];
        word_3 = params_a.words[3];
        (*(s32 *)((u8 *)object + 0x6C)) = word_0;
        (*(s32 *)((u8 *)object + 0x70)) = word_1;
        (*(s32 *)((u8 *)object + 0x74)) = word_2;
        (*(s32 *)((u8 *)object + 0x78)) = word_3;
        word_0 = params_b.words[0];
        word_1 = params_b.words[1];
        word_2 = params_b.words[2];
        word_3 = params_b.words[3];
        (*(s32 *)((u8 *)object + 0x7C)) = word_0;
        (*(s32 *)((u8 *)object + 0x80)) = word_1;
        (*(s32 *)((u8 *)object + 0x84)) = word_2;
        (*(s32 *)((u8 *)object + 0x88)) = word_3;
        *(Row_8194D1E4_Packed8 *)((u8 *)object + 0x8C) = packed_params;
    }
}

/* Sends three effects toward a monster or forward tile, tints and attacks the target, then waits for cleanup. */
void update_three_way_target_effect(ThreeWayTargetSpellBody *effect_arg, ObjectPosition *position) {
    ObjectPosition fallback_pos;
    Row_8194D1E4_Packed8 direction;
    Row_8194D1E4_FourWords transform[2];
    SVECTOR offset;
    ObjectPosition *target_pos;
    SpriteFrameState *tile_or_y_steps;
    DungeonGlobalStatus *effect_pool;
    u8 *effect_pool_page;
    ObjectPosition *origin;

    s16 phase;
    s32 state_or_heading;
    s32 rounded_phase;
    s32 phase_random;
    s32 step_count;
    u8 *input_page;
    u32 blue_component;
    s32 position_valid;
    s32 origin_x, shifted_height, view_heading;
    s32 clear_tint_mask;
    s32 neutral_color;
    u16 start_delay;
    u16 ground_height;
    u16 near_height;
    u16 tint_delay;
    u16 next_state_c1;
    u16 next_state_c2;
    u16 next_state_c3;
    s32 forward_dx;
    s32 forward_dy;
    s32 backtrack_dx;
    s32 backtrack_dy;
    u8 tile_y;
    ActorRecord *actor_or_frame;
    ObjectNodeHeader *effect_data;
    s32 offset_mode;
    void *target;
    ActorRecord *actor_value;
    Row_8194D354_S_80024B54_1 *actor_value_2;

    state_or_heading = effect_arg->spell.phase;
    effect_arg->elapsed_ticks = (u16)(effect_arg->elapsed_ticks + 1);
    switch ((u32)state_or_heading) {
    case 0:
        effect_arg->elapsed_ticks = 0U;
        effect_arg->spell.phase++;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
        allocate_effect_and_initialize_sprite(NODE_HEADER(effect_arg->spell.caster), effect_arg->spell.context, &three_way_target_effect_sprite_source);
    case 1:
        if (*effect_arg->spell.context & 0x80) {
            effect_arg->ticks_left = 0xAU;
            primary_actor_record->unk_A4.halves.high--;
            (*(u8 *)&primary_actor_record->unk_A8) = effect_arg->spell.spell_id;
            next_state_c1 = primary_actor_record->facing;
            effect_arg->spell.phase++;
            effect_arg->launch_facing = next_state_c1;
            if (read_sound_mode_blocking_status(4) != 2) {
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                effect_arg->active_children = 0;
                return;
            }
            play_sound_if_enabled(AUDIO_RESUME_CD);
            effect_arg->active_children = 0;
            return;
        }
        break;
    case 2:
        start_delay = effect_arg->ticks_left - 1;
        effect_arg->ticks_left = start_delay;
        if ((start_delay << 0x10) > 0) {
            break;
        }
        phase_random = rand();
        rounded_phase = phase_random;
        if ((phase_random) < 0) {
            rounded_phase = (phase_random) + 0xFFF;
        }
        origin = &view_reference_entity;
        origin_x = (s32)view_reference_entity.x.v;
        position->x.v = origin_x;
        phase = phase_random - ((rounded_phase >> 12) << 12);
        position->y.v = origin->y.v;
        actor_value = primary_actor_record;
        tile_or_y_steps = &reference_tile_object;
        shifted_height = ((actor_value->ground_height) - 0x50) << 0x10;
        position->z.v = shifted_height;
        view_heading = g_game_work.view.camera_rotation.parts.viewAngle;
        state_or_heading = actor_value->facing;
        offset_mode = 0;
        view_heading += state_or_heading;
        view_heading += 0x100;
        view_heading >>= 7;
        view_heading &= 0x1C;
        actor_or_frame = (void *)(s32)*(s32 *)(view_heading + (long)actor_direction_sprites);
        if (resolve_record_orientation_or_fallback(actor_or_frame, tile_or_y_steps, &offset, offset_mode) != 0) {
            position->x.v = (s32)(position->x.v + (offset.vx << 0x10));
            position->y.v = (s32)(position->y.v + (offset.vy << 0x10));
            position->z.v = (s32)(position->z.v + (offset.vz << 0x10));
        }
        actor_or_frame = primary_actor_record;
        target = scan_actor_along_heading(primary_actor_record, tile_or_y_steps->tile_x,
            tile_or_y_steps->tile_y, (s16)actor_or_frame->facing, 8);
        effect_arg->target = target;
        if (target != NULL) {
            target_pos = NODE_HEADER(target)->position;
        } else {
            target_pos = &fallback_pos;
            step_count = 0;
            target_pos->x.w.i = (tile_or_y_steps->tile_x << 6) + 0x20;
            tile_y = tile_or_y_steps->tile_y;
            target_pos->y.w.i = (tile_y << 6) + 0x20;
            do {
                actor_or_frame = primary_actor_record;
                forward_dx = dir_step_x[(actor_or_frame->facing >> 9) & 7];
                target_pos->x.w.i = (u16)target_pos->x.w.i + (forward_dx << 6);
                forward_dy = dir_step_y[(actor_or_frame->facing >> 9) & 7];
                target_pos->y.w.i = (u16)target_pos->y.w.i + (forward_dy << 6);
                target_pos->z.w.i = (u16)actor_or_frame->ground_height;
                ground_height = get_surface_height_at_record(target_pos);
                target_pos->z.w.i = ground_height;
                if ((s16)ground_height > 0x200) {
                    target_pos->z.w.i =
                        primary_actor_record->ground_height;
                }
                position_valid = check_left_tile_and_center_height((u16)target_pos->x.w.i,
                    (u16)target_pos->y.w.i, (u16)target_pos->z.w.i);
                if ((position_valid << 0x10) != 0) {
                    actor_or_frame = primary_actor_record;
                    backtrack_dx = dir_step_x[(actor_or_frame->facing >> 9) & 7];
                    target_pos->x.w.i = ((u16)target_pos->x.w.i - (backtrack_dx
                        << 5));
                    backtrack_dy = dir_step_y[(actor_or_frame->facing >> 9) & 7];
                    target_pos->y.w.i = ((u16)target_pos->y.w.i - (backtrack_dy
                        << 5));
                    target_pos->z.w.i = (u16)actor_or_frame->ground_height;
                    near_height = get_surface_height_at_record(target_pos);
                    target_pos->z.w.i = near_height;
                    if ((s16)near_height > 0x200) {
                        target_pos->z.w.i =
                            primary_actor_record->ground_height;
                    }
                    break;
                }
                step_count += 1;
            } while (step_count < 8);
        }
        compute_direction_angles_between_points(position->x.w.i, position->y.w.i,
            position->z.w.i, (u16)target_pos->x.w.i,
            (s32)(u16)target_pos->y.w.i, (s32)(u16)target_pos->z.w.i, &direction);
        RotMatrix(&direction, transform);
        allocate_effect_with_endpoints(effect_arg, position, target_pos, phase, transform[0], transform[1], direction);
        allocate_effect_with_endpoints(effect_arg, position, target_pos, (s16)(phase + 0x555), transform[0], transform[1], direction);
        allocate_effect_with_endpoints(effect_arg, position, target_pos, (s16)(phase + 0xAAA), transform[0], transform[1], direction);
        next_state_c2 = effect_arg->spell.phase;
        effect_arg->ticks_left = 0x18U;
        effect_arg->spell.phase = next_state_c2 + 1;
        break;
    case 3:
        actor_or_frame = effect_arg->target;
        if (actor_or_frame != NULL) {
            actor_or_frame->flags1C = actor_or_frame->flags1C | 0x10000000;
            effect_data = NODE_HEADER(effect_arg->target)->sprite;
            if ((s16)effect_arg->ticks_left >= 0xC) {
                ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0C = (u8)(((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0C + 8);
                ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0D = (u8)(((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0D - 8);
                ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0E = (u8)(((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0E - 8);
                if ((u8)((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0C >= 0xE1U) {
                    ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0C = 0xE0U;
                }
                if ((u8)((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0D < 0x20U) {
                    ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0D = 0x20U;
                }
                if ((u8)((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0E < 0x20U) {
                    ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0E = 0x20U;
                }
                input_page = (u8 *)0x80080000;
            } else {
                ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0C = (u8)(((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0C - 8);
                ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0D = (u8)(((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0D + 8);
                ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0E = (u8)(((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0E + 8);
                if ((u8)((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0C < 0x80U) {
                    ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0C = 0x80U;
                }
                if ((u8)((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0D >= 0x81U) {
                    ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0D = 0x80U;
                }
                blue_component = ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0E;
                if (blue_component >= 0x81U) {
                    ((Row_8194D354_S_80024B54_9 *)effect_data)->unk_0E = 0x80U;
                }
                input_page = (u8 *)0x80080000;
            }
        } else {
            input_page = (u8 *)0x80080000;
        }
        if (!(*(u16 *)(input_page + 0x2E94) & 0x8000)) {
            tint_delay = effect_arg->ticks_left - 1;
            effect_arg->ticks_left = tint_delay;
            if ((s16)tint_delay >= 0) {
                break;
            }
        }
        if (effect_arg->target != NULL) {
            apply_attack_power_and_element_effects(effect_arg->target, 0xA, effect_arg->spell.variant, 9,
                (s32)(s16)((effect_arg->launch_facing << 9) + 0x800), effect_arg->spell.caster, 1);
            clear_tint_mask = 0xEFFFFFFF;
            neutral_color = 0x00808080;
            actor_value_2 = effect_arg->target;
            actor_value_2->unk_1C = (s32)(actor_value_2->unk_1C & clear_tint_mask);
            effect_data = NODE_HEADER(actor_value_2)->sprite;
            (effect_data->sprite) = neutral_color;
        }
        /* BYTES: The status block is reached through the page base; naming it as g_dungeon_status changes the compiled unit. */
        effect_pool_page = (u8 *)0x80080000;
        if (effect_arg->active_children != 0) {
            next_state_c3 = effect_arg->spell.phase;
            effect_arg->spell.phase = next_state_c3 + 1;
            break;
        }
    case 4:
        /* BYTES: The status block is reached through the page base; naming it as g_dungeon_status changes the compiled unit. */
        effect_pool_page = (u8 *)0x80080000;
        if (effect_arg->active_children != 0) {
            break;
        }
        effect_pool = (DungeonGlobalStatus *)(effect_pool_page + 0x3460);
        effect_pool->active_actor = NULL;
        effect_pool->activity_counts.parts.pending_action_count = effect_pool->activity_counts.parts.pending_action_count - 1;
        /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
        (*(u16 *)((u8 *)effect_arg + -2)) = (u16) (NODE_HEADER(effect_arg)->flags | 0x8000);
        (*&object_flag_block.flags) = (s32)((*(s32 *)((u8 *)(&object_flag_block.flags) + 0)) | 0x8000);
        return;
    default:
        break;
    }
    effect_arg->active_children = 0;
    return;
}
