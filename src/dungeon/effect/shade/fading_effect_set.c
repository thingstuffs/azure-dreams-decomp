#include "dungeon/level/tile_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
/* Linked line travel, expanding spiral particles, sprite fades, and nearby status effects. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/effect/shade/fading_effect_set.h"
#include "dungeon/effect.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "shared/game_work.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect/shade.h"
#include "shared/dungeon_effect_state.h"
#include "shared/dungeon_height_query.h"
void (*const dungeon_ovl_188898c_entry)(LinkedPathEffectBody *input_ctrl, ObjectPosition *input_motion, SpriteFrameState *render_data) = move_linked_effect_along_path;

/* Attempts a status effect on compatible, eligible actors within two tiles of the supplied center. */
void apply_status_to_nearby_actors(s32 x, s32 y, ActorRecord *caster, s32 flags) {
    ActorRecord *actor = dungeon_actor_ring_anchor;
    x = (s16)x;
    y = (s16)y;
    flags = ((u8)flags >> 2) + 0x10;
    do {
        if ((s16)check_entity_interaction_compatibility(caster, actor) != 0) {
            SpriteFrameState *sprite = NODE_HEADER(actor)->sprite;
            if (abs(sprite->tile_x - x) < 3 && abs(sprite->tile_y - y) < 3 && (s16)check_entity_eligibility(actor) != 0) {
                s32 amount = flags + (generate_random_value() & 3);
                s32 mode = 0x10;
                if (current_spell_effect_variant == 0xFF) mode = 0xFF;
                try_apply_status_effect(actor, mode, amount);
            }
        }
        actor = NODE_BODY(actor->next_actor_header);
    } while (actor != dungeon_actor_ring_anchor);
}

/* Expands and fades a sprite while stepping its height by -8, removing it at zero intensity or
   animation completion. */
void advance_fading_effect(GrayscaleFadeSpriteBody *effect, ObjectPosition *position, SpriteFrameState *render_data)
{
    u16 coordinate;
    u8 intensity;

    effect->owner->active++;
    coordinate = render_data->scale_y;
    intensity = render_data->color.c.b;
    coordinate += 0x400;
    intensity -= 4;
    render_data->scale_y = coordinate;
    render_data->scale_x = coordinate;
    render_data->color.c.b = intensity;
    render_data->color.c.g = intensity;
    render_data->color.c.r = intensity;
    if (intensity == 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    position->z.w.i -= 8;
    advance_sprite_animation_and_textures(render_data);
    if (render_data->flags & 0x6000) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a gray sprite with the supplied intensity at the source coordinates and a small randomized
   height offset. */
void create_randomized_grayscale_effect(LinkedPathEffectBody *owner, ObjectPosition *source_pos, u8 intensity) {
    SpriteFrameState *render_state;
    ObjectPosition *effect_pos;
    ObjectNodeHeader *effect;
    GrayscaleFadeSpriteBody *body;

    effect = allocate_flagged_object_node(0x212);
    if (effect != NULL) {
        render_state = effect->sprite;
        effect->update_callback = advance_fading_effect;
        body = NODE_BODY(effect);
        body->owner = owner;
        render_state->color.c.b = intensity;
        render_state->color.c.g = intensity;
        render_state->color.c.r = intensity;
        select_record_entry_and_value(render_state, &rising_sprite_entries, 0);
        render_state->scale_y = 0x1800;
        render_state->scale_x = 0x1800;
        render_state->clut = 0x7E0B;
        render_state->tpage_abr = (u16) (render_state->tpage_abr | 0x60);
        render_state->flags = (u16) (render_state->flags | 0x10C);
        register_node(effect, project_sprite_chain);
        effect_pos = effect->position;
        effect_pos->x.w.i = (u16) source_pos->x.w.i;
        effect_pos->y.w.i = (u16) source_pos->y.w.i;
        effect_pos->z.w.i = (s16) ((source_pos->z.w.i + (rand() % 17)) - 8);
    }
}

/* Emits grayscale particles along three expanding spirals, fades the emission color, and signals
   completion. */
void animate_spiral_grayscale_effect(CoordinateSpriteObjectBody *effect, ObjectPosition *position) {
    s32 radial_product;
    s32 fade_angle;
    s32 grow_angle;
    s32 grow_point;
    s32 fade_angle_fixed;
    s32 grow_angle_fixed;
    u16 angular_speed;
    LinkedPathEffectBody *effect_data;
    s16 state;

    effect_data = effect->owner;
    effect_data->active++;
    effect->phase_ticks = (s16)((u16)effect->phase_ticks + 1);
    state = (s16)effect->phase;
    switch (state) {
    case 0:
        position->z.w.i =
            (position->z.w.i - 4);
        create_randomized_grayscale_effect(effect->owner, position, effect->brightness);
        if (effect->phase_ticks < 8) {
            return;
        }
        {
            s32 next_state;
            next_state = effect->phase + 1;
            effect->phase_ticks = 0;

            effect->phase = next_state;
        }
        return;
    case 1:
        grow_point = 0;
        grow_angle_fixed = grow_point;
        effect->radius = (effect->radius + 6);
        angular_speed = effect->angular_speed + 0x10;
        effect->angular_speed = angular_speed;
        effect->angle = (effect->angle + angular_speed);
        do {
            grow_angle = grow_angle_fixed >> 0x10;
            radial_product = (rsin((s16) effect->angle + grow_angle)
                >> 4) * (s16) effect->radius;
            position->x.w.i =
                (position->velocity_x.w.i + (radial_product >> 8));
            radial_product = (rcos((s16) effect->angle + grow_angle)
                >> 4) * (s16) effect->radius;
            position->y.w.i =
                (position->velocity_y.w.i + (radial_product >> 8));
            if ((check_left_tile_and_center_height((u16)position->x.w.i,
                (u16)position->y.w.i,
                position->z.w.i) << 0x10) == 0) {
                create_randomized_grayscale_effect(effect->owner, position, effect->brightness);
            }
            grow_angle_fixed += 0x05550000;
            grow_point += 1;
        } while (grow_point < 3);
        if (effect->phase_ticks < 0x20) {
            return;
        }
        {
            s32 next_state;
            next_state = effect->phase + 1;
            effect->phase_ticks = 0;

            effect->phase = next_state;
        }
        return;
    case 2:
        grow_point = 0;
        fade_angle_fixed = grow_point;
        effect->radius = (effect->radius + 6);
        effect->angle = (effect->angle + effect->angular_speed);
        do {
            fade_angle = fade_angle_fixed >> 0x10;
            radial_product = (rsin((s16) effect->angle + fade_angle)
                >> 4) * (s16) effect->radius;
            position->x.w.i =
                (position->velocity_x.w.i + (radial_product >> 8));
            radial_product = (rcos((s16) effect->angle + fade_angle)
                >> 4) * (s16) effect->radius;
            position->y.w.i =
                (position->velocity_y.w.i + (radial_product >> 8));
            if ((check_left_tile_and_center_height((u16)position->x.w.i,
                (u16)position->y.w.i,
                position->z.w.i) << 0x10) == 0) {
                create_randomized_grayscale_effect(effect->owner, position, effect->brightness);
            }
            fade_angle_fixed += 0x05550000;
            grow_point += 1;
        } while (grow_point < 3);
        effect->brightness = (u8) (effect->brightness - 8);
        if (effect->phase_ticks < 8) {
            return;
        }
        {
            s32 next_state;
            next_state = effect->phase + 1;
            effect->phase_ticks = 0;

            effect->phase = next_state;
        }
        return;
    case 3:

        effect->owner->ready = 1;
        NODE_HEADER(effect)->flags |= 0x8000;
        {
            ObjectFlagBlock *global_flags;
            global_flags = &object_flag_block;
            global_flags->flags |= 0x8000;
        }
        return;
    default:
        effect->phase = 3;
    }
}

/* Creates a controller for three expanding particle spirals, saving the owner and a copy of the origin
   coordinates. */
void create_coordinate_sprite_object(LinkedPathEffectBody *owner, ObjectPosition *coords) {
    u32 owner_value;
    u16 x;
    u16 y;
    u16 z;
    ObjectNodeHeader *object;
    CoordinateSpriteObjectBody *state;
    ObjectPosition *coord_pairs;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        object->update_callback = animate_spiral_grayscale_effect;
        state = NODE_BODY(object);
        state->phase = 0;
        state->phase_ticks = 0;
        owner_value = owner->spell.variant;
        state->radius = 0;
        state->angle = 0;
        state->angular_speed = 0;
        state->owner = owner;
        state->brightness = 0x40;
        state->spell_variant = owner_value;
        coord_pairs = object->position;
        x = coords->x.w.i;
        coord_pairs->velocity_x.w.i = x;
        coord_pairs->x.w.i = x;
        y = coords->y.w.i;
        coord_pairs->velocity_y.w.i = y;
        coord_pairs->y.w.i = y;
        z = coords->z.w.i;
        coord_pairs->velocity_z.w.i = z;
        coord_pairs->z.w.i = z;
    }
}

/* Shrinks and brightens a sprite, then signals its owner and removes it when the animation finishes. */
void shrink_and_brighten_effect(DelayAndFadeParticleBody *state_ref, ObjectPosition *unused, SpriteFrameState *effect) {
    u16 scale;
    u8 brightness;
    LinkedPathEffectBody *state;

    state = state_ref->owner;
    state->active++;
    scale = effect->scale_y - 0x400;
    brightness = effect->color.c.b + 4;
    effect->scale_y = scale;
    effect->scale_x = scale;
    effect->color.c.b = brightness;
    effect->color.c.g = brightness;
    effect->color.c.r = brightness;
    advance_sprite_animation_and_textures(effect);
    if (effect->flags & 0x6000) {
        state_ref->owner->ready = 1;
        NODE_HEADER(state_ref)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a large gray sprite at the supplied coordinates with a shrinking and brightening callback. */
void create_shrinking_brightening_gray_sprite(LinkedPathEffectBody *owner, ObjectPosition *source_data) {
    ObjectNodeHeader *obj;
    DelayAndFadeParticleBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *dst;
    ObjectPosition *src;

    obj = allocate_flagged_object_node(0x212);
    if (obj != 0) {
        obj->update_callback = shrink_and_brighten_effect;
        sprite = obj->sprite;
        body = NODE_BODY(obj);
        body->owner = owner;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        select_record_entry_and_value(sprite, shrinking_gray_sprite_animation_list, 0);
        sprite->scale_y = 0x4000;
        sprite->scale_x = 0x4000;
        sprite->clut = 0x7E0B;
        sprite->tpage_abr |= 0x60;
        sprite->flags |= 0x10C;
        register_node(obj, project_sprite_chain);
        dst = obj->position;
        src = source_data;
        dst->x.w.i = src->x.w.i;
        dst->y.w.i = src->y.w.i;
        dst->z.w.i = src->z.w.i;
    }
}

/* Returns the end-minus-start difference as a 32-bit value. */
static __inline__ s32 first_delta_s32_s32(s32 end, s32 start)
{
    return end - start;
}

/* Interpolate and shade a line, project its endpoints, and add it to the ordering table. */
s32 interpolate_shade_and_queue_line(LinkedPathEffectBody *line_data, SpriteFrameState *unused_render_context)
{
    LinkedPathEffectBody *line;
    s32 line_red;
    ShadedSpellLineScratch *scratch = (ShadedSpellLineScratch *)0x1F800000;
    LINE_G2 *packet;
    s32 *projection_work_a;
    s32 *projection_work_b;
    Fixed1616 coord_delta;
    s32 bit_mask;
    s32 index;
    s32 multiplier;
    s32 coord_y;
    s32 first_z;
    s32 second_z;
    s32 depth;
    s32 depth_sum;
    s32 result;
    u32 *ordering_table;
    GpuContext *render_ctx = g_game_work.draw_buffer;

    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = render_ctx->packetCursor;
    line = line_data;
    render_ctx->packetCursor = packet + 1;

    ((GpuLinkTag *)&packet->tag)->len = 4;
    packet->code = 0x50;

    scratch->start_x = (u16)line->saved.x.w.i;
    scratch->start_y = (u16)line->saved.y.w.i;
    scratch->start_z = (u16)line->saved.z.w.i;
    scratch->end_x = (u16)line->target[0].w.i;
    scratch->end_y = (u16)line->target[1].w.i;
    scratch->end_z = (u16)line->target[2].w.i;

    index = line->timer - 1;
    switch (index) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:

    {
        s32 x0;
        s32 mask;
        s32 y0;
        s32 z0;
        s32 step_x;
        s32 step_y;
        s32 end_z;

        coord_delta.v = first_delta_s32_s32(scratch->end_x,
            (x0 = scratch->start_x)) << 16;
        coord_delta.v >>= 3;
        coord_delta.v *= line->timer + 1;

        y0 = scratch->start_y;
        mask = 0xFFFF0000;
        step_x = (coord_delta.v & mask) >> 16;
        coord_delta.w.i = scratch->end_y - y0;
        coord_delta.v &= mask;
        scratch->end_x = x0 + step_x;
        coord_delta.v >>= 3;
        coord_delta.v *= line->timer + 1;

        end_z = scratch->end_z;
        z0 = scratch->start_z;
        step_y = coord_delta.w.i;
        coord_delta.w.i = end_z - z0;
        coord_delta.v &= mask;
        scratch->end_y = y0 + step_y;
        coord_delta.v >>= 3;
        coord_delta.v *= line->timer + 1;
        z0 += coord_delta.w.i;
        scratch->end_z = z0;
    }
        {
            s32 level;

            bit_mask = line->timer;
            multiplier = 15;
            level = bit_mask + 1;
            line_red = (level * multiplier);
            multiplier = 23;
            coord_y = level * multiplier;
            level = 0x40;
            packet->r0 = level;
            packet->g0 = level;
            packet->b0 = level;
            level -= (7 - bit_mask) * 8;
            multiplier = line_red + 0x40;
            packet->g1 = level;
            packet->r1 = multiplier;
            multiplier = coord_y + 0x40;
            packet->b1 = multiplier;
        }
        break;
    case 7:

        packet->r0 = 0x40;
        packet->g0 = 0x40;
        packet->b0 = 0x40;
        packet->r1 = 0x7F;
        packet->g1 = 0;
        packet->b1 = 0xFF;
        break;
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:

    {
        s32 x0;
        s32 mask;
        s32 y0;
        s32 z0;
        s32 step_x;
        s32 step_y;
        s32 end_z;

        coord_delta.v = first_delta_s32_s32(scratch->end_x,
            (x0 = scratch->start_x)) << 16;
        coord_delta.v >>= 3;
        coord_delta.v *= line->timer - 7;

        y0 = scratch->start_y;
        mask = 0xFFFF0000;
        step_x = (coord_delta.v & mask) >> 16;
        coord_delta.w.i = scratch->end_y - y0;
        coord_delta.v &= mask;
        scratch->start_x = x0 + step_x;
        coord_delta.v >>= 3;
        coord_delta.v *= line->timer - 7;

        end_z = scratch->end_z;
        z0 = scratch->start_z;
        step_y = coord_delta.w.i;
        coord_delta.w.i = end_z - z0;
        coord_delta.v &= mask;
        scratch->start_y = y0 + step_y;
        coord_delta.v >>= 3;
        coord_delta.v *= line->timer - 7;
        z0 += coord_delta.w.i;
        scratch->start_z = z0;
    }
        {
            s32 k;
            s32 k23;

            coord_y = line->timer;
            k = 15;
            bit_mask = coord_y - 7;
            line_red = (bit_mask * k);
            k23 = 23;
            bit_mask *= k23;
            packet->g1 = 0;
            packet->g0 = (k - coord_y) * 8;
            multiplier = 0x7F;
            packet->r1 = multiplier;
            multiplier = 0xFF;
            packet->b1 = multiplier;
            multiplier = line_red + 0x40;
            packet->r0 = multiplier;
            multiplier = bit_mask + 0x40;
            packet->b0 = multiplier;
        }
        break;
    }

    projection_work_a = &scratch->depth_cue;
    projection_work_b = &scratch->gte_flag;
    /* The projector reads a short vector and writes the screen pair as one word. */
    first_z = RotTransPers((SVECTOR *)&scratch->start_x,
                            (s32 *)&scratch->start_screen_x, projection_work_a, projection_work_b);
    scratch->start_depth = first_z;
    second_z = RotTransPers((SVECTOR *)&scratch->end_x,
                             (s32 *)&scratch->end_screen_x, projection_work_a, projection_work_b);
    scratch->end_depth = second_z;

    packet->x0 = scratch->start_screen_x;
    packet->y0 = scratch->start_screen_y;
    packet->x1 = scratch->end_screen_x;
    packet->y1 = scratch->end_screen_y;

    depth_sum = scratch->start_depth;
    depth_sum += scratch->end_depth;
    depth = (s32)(depth_sum + ((u32)depth_sum >> 31)) >> 1;
    scratch->depth_bucket = depth;
    if ((u32)depth < 0x1E0U) {
        unsigned long entry_addr;
        u32 *ot_base;
        s32 low_mask;
        low_mask = 0x00FFFFFF;
        entry_addr = depth << 2;
        ot_base = scratch->ordering_table;
        depth = 0xFF000000;
        /* BYTES: The depth calculation and link write change when the table is indexed directly. */
        entry_addr += (unsigned long)ot_base;
        ((GpuLinkTag *)&packet->tag)->addr = *(u32 *)entry_addr & low_mask;

        index = scratch->depth_bucket;
        ordering_table = scratch->ordering_table;
        ordering_table[index] =
            (ordering_table[index] & depth) |
            ((unsigned long)packet & low_mask);
    }

    result = 0;
    return result;
}

/* Moves a line effect to a linked actor or forward tile, runs two arrival effects, and applies a nearby status effect. */
void move_linked_effect_along_path(LinkedPathEffectBody *input_ctrl, ObjectPosition *input_motion, SpriteFrameState *render_data)
{
    ActorRecord *root;
    ObjectNodeHeader *root_prefix;
    /* The target sprite and direction step share one temporary. */
    void *lookup;
    SpriteFrameState *target_sprite;
    SpriteFrameState *lookup_2;
    ObjectPosition *source_motion;
    ObjectPosition *linked_motion;
    ActorRecord *linked_root;
    ActorRecord *linked_root_2;
    ActorRecord *linked_root_3;
    SVECTOR offsets;
    u16 end_x;
    u16 end_y;
    s32 steps;
    s32 coord_diff;
    s32 origin_coord;
    s32 floor_height;
    u16 cell_x;
    u16 cell_y;
    u16 source_z;
    s32 state;
    u32 elapsed;

    elapsed = (u16)input_ctrl->timer;
    state = input_ctrl->spell.phase;
    root = input_ctrl->spell.caster;
    input_ctrl->timer = elapsed + 1;
    switch (state) {
    case 0:
        input_ctrl->timer = 0;
        input_ctrl->spell.phase++;
        input_ctrl->angle = (root->facing >> 9) & 7;
        input_ctrl->ready = 0;
        render_data->color.word = 0x00808080;

    case 1:
        root_prefix = NODE_HEADER(root);
        if (resolve_record_orientation_or_fallback(root_prefix->sprite->source, root_prefix->sprite, &offsets, 0) == 0) {
            if (!(root_prefix->sprite->flags & 0x8000)) {
                break;
            }
        }

        source_motion = root_prefix->position;
        input_motion->x.w.i = source_motion->x.w.i;
        input_motion->y.w.i = source_motion->y.w.i;
        source_z = source_motion->z.w.i;
        input_motion->z.w.i = source_z;
        if (!(root_prefix->sprite->flags & 0x8000)) {
            input_motion->x.w.i += offsets.vx;
            input_motion->y.w.i += offsets.vy;
            input_motion->z.w.i += offsets.vz;
        } else {
            input_motion->z.w.i = source_z - 64;
        }
        if (!(*input_ctrl->spell.context & 0x80)) {
            break;
        }

        input_ctrl->saved = *input_motion;
        linked_root = root->target;
        if (linked_root != 0) {
            linked_motion = NODE_HEADER(linked_root)->position;

            origin_coord = input_motion->x.w.i;
            offsets.vx = abs(linked_motion->x.w.i - origin_coord);

            offsets.vy = abs(linked_motion->y.w.i - input_motion->y.w.i);

            linked_root_2 = root->target;
            origin_coord = input_motion->z.w.i;
            offsets.vz = abs(linked_root_2->ground_height - origin_coord);

            linked_root_3 = root->target;
            lookup = NODE_HEADER(linked_root_3)->sprite;
            target_sprite = lookup;
            input_ctrl->cell_x = target_sprite->tile_x;
            input_ctrl->cell_y = target_sprite->tile_y;

            input_ctrl->target[0].v = linked_motion->x.v;
            input_ctrl->target[1].v = linked_motion->y.v;
            linked_root_2 = root->target;
            coord_diff = (u16)linked_root_2->ground_height;
            input_ctrl->target[2].w.frac = 0;
            input_ctrl->target[2].w.i = coord_diff;

            input_motion->velocity_x.v = (input_ctrl->target[0].v - input_motion->x.v) / 15;
            input_motion->velocity_y.v = (input_ctrl->target[1].v - input_motion->y.v) / 15;
            input_motion->velocity_z.v = (input_ctrl->target[2].v - input_motion->z.v) / 15;
            input_ctrl->timer = 0;
            input_ctrl->spell.phase++;
            break;
        }

        steps = 0;
        lookup_2 = root_prefix->sprite;
        cell_x = lookup_2->tile_x;
        cell_y = lookup_2->tile_y;
        end_x = cell_x;
        end_y = cell_y;

        do {
            if ((s16)check_layer_offset_height(((s16)cell_x << 6) & 0xFFC0,
                ((s16)cell_y << 6) & 0xFFC0,
                root->ground_height,
                (s16)(input_ctrl->angle << 9)) != 0) {
                break;
            }

            {
                s16 *step_x;
                s16 *step_y;
                s32 height;
                s32 direction;
                u16 root_z;

                direction = (s16)input_ctrl->angle;
                root_z = root->ground_height;
                lookup = &dir_step_x[direction];
                step_x = lookup;
                height = (s16)(root_z - 32);
                step_y = &dir_step_y[direction];
                floor_height = sample_terrain_surface_height((((s16)cell_x + *step_x) << 6) + 32 & 0xFFE0,
                    (((s16)cell_y + *step_y) << 6) + 32 & 0xFFE0,
                    height);
            }
            if ((s16)floor_height >= 513) {
                break;
            }
            if ((s16)(floor_height - root->ground_height) < -63) {
                break;
            }

            {
                s32 direction;

                direction = (s16)input_ctrl->angle;
                steps++;
                cell_x += dir_step_x[direction];
                cell_y += dir_step_y[direction];
                end_x = cell_x;
                end_y = cell_y;
            }
        } while (steps < 8);

        {

            linked_motion = (ObjectPosition *)input_ctrl->target;
            linked_motion->z.v = 0;
            linked_motion->y.v = 0;
            input_ctrl->target[0].v = 0;
            linked_motion->x.w.i = ((end_x << 16) >> 10) + 32;
            linked_motion->y.w.i = ((end_y << 16) >> 10) + 32;
            linked_motion->z.w.i = -1024;
            linked_motion->z.w.i = sample_terrain_surface_height((u16)linked_motion->x.w.i,
                (u16)linked_motion->y.w.i, -1024);
            if ((s16)linked_motion->z.w.i >= 513) {
                linked_motion->z.w.i = input_motion->z.w.i + 32;
            }
        }

        input_motion->velocity_x.v = (input_ctrl->target[0].v - input_motion->x.v) / 15;
        input_motion->velocity_y.v = (input_ctrl->target[1].v - input_motion->y.v) / 15;
        input_motion->velocity_z.v = (input_ctrl->target[2].v - input_motion->z.v) / 15;
        input_ctrl->cell_x = end_x;
        input_ctrl->cell_y = end_y;
        goto advance;

    case 2:
        input_motion->x.v += input_motion->velocity_x.v;
        input_motion->y.v += input_motion->velocity_y.v;
        input_motion->z.v += input_motion->velocity_z.v;
        interpolate_shade_and_queue_line(input_ctrl, render_data);
        if (input_ctrl->timer < 15) {
            break;
        }
        input_ctrl->timer = 0;
        input_ctrl->spell.phase++;
        create_shrinking_brightening_gray_sprite(input_ctrl, input_motion);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case 3:
        if (input_ctrl->ready == 0) {
            break;
        }
        input_ctrl->timer = 0;
        input_ctrl->ready = 0;
        input_ctrl->spell.phase++;
        create_coordinate_sprite_object(input_ctrl, input_motion);
        break;

    case 4:
        if (input_ctrl->ready == 0) {
            break;
        }
        apply_status_to_nearby_actors(input_ctrl->cell_x, input_ctrl->cell_y, root, input_ctrl->spell.variant);

advance:
        input_ctrl->timer = 0;
        input_ctrl->spell.phase++;
        break;

    case 5:
        if (input_ctrl->active == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_HEADER(input_ctrl)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }

    default:
        break;
    }

    input_ctrl->active = 0;
}
