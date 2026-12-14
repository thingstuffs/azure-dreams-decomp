#include "dungeon/level/tile_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
/* Linked line travel, directional sprite rings, timed fades, and nearby status effects. */
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite/advance_fading_effect.h"
#include "dungeon/effect.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/actor/state.h"
#include "shared/dungeon_height_query.h"
void (*const dungeon_ovl_188298c_entry)(LinkedTargetEffectBody *ctrl, ObjectPosition *motion, SpriteFrameState *render_data) = move_to_linked_object;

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

/* Expands and fades a sprite, restarts at frame 4 after its first completed animation, and removes it
   after the second. */
void fade_sprite_and_replay_once(RisingReplaySpriteBody *state, ObjectPosition *unused, SpriteFrameState *effect)
{
    u16 size;
    u8 brightness;

    state->owner->active++;
    size = effect->scale_y + 0x400;
    brightness = effect->color.c.b - 4;
    effect->scale_y = size;
    effect->scale_x = size;
    effect->color.c.b = brightness;
    effect->color.c.g = brightness;
    effect->color.c.r = brightness;
    advance_sprite_animation_and_textures(effect);

    if (effect->flags & 0x6000) {
        if (state->replayed != 0) {
            NODE_HEADER(state)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        } else {
            select_record_entry_and_value(effect, rising_sprite_entries, 4);
            state->replayed = 1;
        }
    }
}

/* Creates a gray sprite at the source's horizontal coordinates with a randomized vertical offset. */
void spawn_rising_sprite_at_source(LinkedTargetEffectBody *owner, ObjectPosition *source)
{
    s32 roll;
    /* The sprite and position share one address temporary across the calls. */
    void *component;
    SpriteFrameState *render;
    ObjectPosition *position;
    int white;
    ObjectNodeHeader *obj;
    RisingReplaySpriteBody *body;

    obj = allocate_flagged_object_node(0x212);
    if (obj != 0) {
        body = NODE_BODY(obj);
        body->owner = owner;
        obj->update_callback = fade_sprite_and_replay_once;
        component = obj->sprite;
        render = component;
        body->replayed = 0;
        white = 0x80;
        render->color.c.b = white;
        render->color.c.g = white;
        render->color.c.r = white;
        select_record_entry_and_value(render, rising_sprite_entries, 0);
        render->scale_y = 0x1000;
        render->scale_x = 0x1000;
        render->clut = 0x7E0B;
        render->tpage_abr = (u16) (render->tpage_abr | 0x60);
        render->flags = (u16) (render->flags | 0x10C);
        register_node(obj, project_sprite_chain);
        component = obj->position;
        rand();
        position = component;
        position->x.w.i = source->x.w.i;
        position->y.w.i = source->y.w.i;
        roll = rand();
        position->z.w.i = (s16) (((u16)source->z.w.i - 0x40) - (roll % 16));
    }
}

/* Advances sprite animation, spawns a child at update 10, and removes the effect when its animation
   finishes. */
void animate_and_spawn_rising_sprite(RadiusDirectionalEffectsBody *state, ObjectPosition *context, SpriteFrameState *target) {
    u16 update_count;
    LinkedTargetEffectBody *linked_object;

    linked_object = state->owner;
    linked_object->active++;
    advance_sprite_animation_and_textures(target);
    update_count = state->update_count + 1;
    state->update_count = update_count;
    if ((s16) update_count == 0xA) {
        spawn_rising_sprite_at_source(state->owner, context);
    }
    if (target->flags & 0x6000) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}

/* Creates a center sprite or sprites along eight radial tile directions, stopping each direction at
   blocked terrain. */
void create_radius_directional_effects(LinkedTargetEffectBody *owner, ObjectPosition *origin_arg, s16 radius_arg, u8 *blocked_dirs) {
    s16 target_y;
    s16 target_x;
    s32 source_y;
    s32 source_x;
    s32 direction;
    SpriteFrameState *effect_data;
    RadiusDirectionalEffectsBody *body;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    s16 tile_x;
    s16 tile_dy;
    s16 origin_z;

    if (radius_arg == 0) {
        effect = allocate_flagged_object_node(0x212);
        if (effect != 0) {
            effect_data = effect->sprite;
            effect->update_callback = animate_and_spawn_rising_sprite;
            body = NODE_BODY(effect);
            body->owner = owner;
            body->update_count = 0;
            effect_data->color.c.b = 0x80;
            effect_data->color.c.g = 0x80;
            effect_data->color.c.r = 0x80;
            select_record_entry_and_value(effect_data, countdown_sprite_entries, 0);
            effect_data->scale_x = 0x1000;
            effect_data->scale_y = 0x3000;
            effect_data->clut = 0x7E0B;
            effect_data->tpage_abr |= 0x20;
            effect_data->flags |= 0x10C;
            register_node(effect, project_sprite_chain);
            position = effect->position;
            position->x.w.i = origin_arg->x.w.i;
            position->y.w.i = origin_arg->y.w.i;
            position->z.w.i = origin_arg->z.w.i;
        }
    } else {
        for (direction = 0; direction < 8; direction++) {
            if (blocked_dirs[direction] == 0) {
                source_x = origin_arg->x.w.i;
                tile_x = (source_x / 64) + ((u16)dir_step_x[direction] * (u16)radius_arg);
                source_y = origin_arg->y.w.i;
                tile_dy = (source_y / 64) + (u16)dir_step_y[direction] * (u16)radius_arg;
                origin_z = origin_arg->z.w.i;
                target_x = ((tile_x << 0x10) >> 0xA) + 0x20;
                target_y = ((tile_dy << 0x10) >> 0xA) + 0x20;
                if ((check_left_tile_and_center_height(target_x & 0xFFE0, target_y & 0xFFE0, origin_z) << 0x10) != 0) {
                    blocked_dirs[direction] = 1;
                    continue;
                }
                effect = allocate_flagged_object_node(0x212);
                if (effect != 0) {
                    effect_data = effect->sprite;
                    effect->update_callback = animate_and_spawn_rising_sprite;
                    body = NODE_BODY(effect);
                    body->owner = owner;
                    body->update_count = 0;
                    effect_data->color.c.b = 0x40;
                    effect_data->color.c.g = 0x40;
                    effect_data->color.c.r = 0x40;
                    select_record_entry_and_value(effect_data, countdown_sprite_entries, 0);
                    effect_data->scale_x = 0x1000;
                    effect_data->scale_y = 0x1800;
                    effect_data->clut = 0x7E0B;
                    effect_data->tpage_abr |= 0x20;
                    effect_data->flags |= 0x10C;
                    register_node(effect, project_sprite_chain);
                    position = effect->position;
                    position->x.w.i = target_x;
                    position->y.w.i = target_y;
                    position->z.w.i = origin_arg->z.w.i;
                    position->z.w.i = get_surface_height_at_record(position);
                }
            }
        }
    }
}

/* Returns the end-minus-start difference as a 32-bit value. */
static __inline__ s32 first_delta_s32_s32(s32 end, s32 start)
{
    return end - start;
}

/* Interpolates and projects a shaded line, then links it into the depth ordering table. */
s32 project_and_queue_shaded_line(LinkedTargetEffectBody *line, SpriteFrameState *unused_render_context)
{
    LinkedTargetEffectBody *line_or_red;
    s32 line_red;
    ShadedSpellLineScratch *scratch = (ShadedSpellLineScratch *)0x1F800000;
    LINE_G2 *packet;
    s32 *projection_out_a;
    s32 *projection_out_b;
    Fixed1616 delta;
    s32 mask_or_phase;
    s32 phase_or_depth;
    s32 multiplier;
    s32 y;
    s32 first_z;
    s32 second_z;
    s32 depth_or_tag;
    s32 depth_sum;
    u32 *ordering_table;
    GpuContext *render_ctx = g_game_work.draw_buffer;

    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = render_ctx->packetCursor;
    line_or_red = line;
    render_ctx->packetCursor = packet + 1;

    ((GpuLinkTag *)&packet->tag)->len = 4;
    packet->code = 0x50;

    scratch->start_x = (u16)line_or_red->saved.x.w.i;
    scratch->start_y = (u16)line_or_red->saved.y.w.i;
    scratch->start_z = (u16)line_or_red->saved.z.w.i;
    scratch->end_x = (u16)line_or_red->target[0].w.i;
    scratch->end_y = (u16)line_or_red->target[1].w.i;
    scratch->end_z = (u16)line_or_red->target[2].w.i;

    phase_or_depth = line_or_red->timer - 1;
    switch (phase_or_depth) {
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

        delta.v = first_delta_s32_s32(scratch->end_x, (x0 = scratch->start_x))
        << 16;
        delta.v >>= 3;
        delta.v *= line_or_red->timer + 1;

        y0 = scratch->start_y;
        mask = 0xFFFF0000;
        step_x = (delta.v & mask) >> 16;
        delta.w.i = scratch->end_y - y0;
        delta.v &= mask;
        scratch->end_x = x0 + step_x;
        delta.v >>= 3;
        delta.v *= line_or_red->timer + 1;

        end_z = scratch->end_z;
        z0 = scratch->start_z;
        step_y = delta.w.i;
        delta.w.i = end_z - z0;
        delta.v &= mask;
        scratch->end_y = y0 + step_y;
        delta.v >>= 3;
        delta.v *= line_or_red->timer + 1;
        z0 += delta.w.i;
        scratch->end_z = z0;
    }
        {
            s32 level;

            mask_or_phase = line_or_red->timer;
            multiplier = 15;
            level = mask_or_phase + 1;
            line_red = (level * multiplier);
            multiplier = 23;
            y = level * multiplier;
            level = 0x40;
            packet->r0 = level;
            packet->g0 = level;
            packet->b0 = level;
            level -= (7 - mask_or_phase) * 8;
            multiplier = line_red + 0x40;
            packet->g1 = level;
            packet->r1 = multiplier;
            multiplier = y + 0x40;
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

        delta.v = first_delta_s32_s32(scratch->end_x, (x0 = scratch->start_x))
        << 16;
        delta.v >>= 3;
        delta.v *= line_or_red->timer - 7;

        y0 = scratch->start_y;
        mask = 0xFFFF0000;
        step_x = (delta.v & mask) >> 16;
        delta.w.i = scratch->end_y - y0;
        delta.v &= mask;
        scratch->start_x = x0 + step_x;
        delta.v >>= 3;
        delta.v *= line_or_red->timer - 7;

        end_z = scratch->end_z;
        z0 = scratch->start_z;
        step_y = delta.w.i;
        delta.w.i = end_z - z0;
        delta.v &= mask;
        scratch->start_y = y0 + step_y;
        delta.v >>= 3;
        delta.v *= line_or_red->timer - 7;
        z0 += delta.w.i;
        scratch->start_z = z0;
    }
        {
            s32 k;
            s32 k23;

            y = line_or_red->timer;
            k = 15;
            mask_or_phase = y - 7;
            line_red = (mask_or_phase * k);
            k23 = 23;
            mask_or_phase *= k23;
            packet->g1 = 0;
            packet->g0 = (k - y) * 8;
            multiplier = 0x7F;
            packet->r1 = multiplier;
            multiplier = 0xFF;
            packet->b1 = multiplier;
            multiplier = line_red + 0x40;
            packet->r0 = multiplier;
            multiplier = mask_or_phase + 0x40;
            packet->b0 = multiplier;
        }
        break;
    }

    projection_out_a = &scratch->depth_cue;
    projection_out_b = &scratch->gte_flag;
    /* The projector reads a short vector and writes the screen pair as one word. */
    first_z = RotTransPers((SVECTOR *)&scratch->start_x,
                            (s32 *)&scratch->start_screen_x, projection_out_a, projection_out_b);
    scratch->start_depth = first_z;
    second_z = RotTransPers((SVECTOR *)&scratch->end_x,
                             (s32 *)&scratch->end_screen_x, projection_out_a, projection_out_b);
    scratch->end_depth = second_z;

    packet->x0 = scratch->start_screen_x;
    packet->y0 = scratch->start_screen_y;
    packet->x1 = scratch->end_screen_x;
    packet->y1 = scratch->end_screen_y;

    depth_sum = scratch->start_depth;
    depth_sum += scratch->end_depth;
    depth_or_tag = (s32)(depth_sum + ((u32)depth_sum >> 31)) >> 1;
    scratch->depth_bucket = depth_or_tag;
    if ((u32)depth_or_tag < 0x1E0U) {
        s32 entry_offset;
        u32 *ot_base;
        s32 low_mask;
        low_mask = 0x00FFFFFF;
        entry_offset = depth_or_tag << 2;
        ot_base = scratch->ordering_table;
        depth_or_tag = 0xFF000000;
        /* BYTES: Keep the byte offset until the load so the shift precedes the table lookup. */
        ((GpuLinkTag *)&packet->tag)->addr = ot_base[entry_offset >> 2] & low_mask;

        phase_or_depth = scratch->depth_bucket;
        ordering_table = scratch->ordering_table;
        ordering_table[phase_or_depth] =
            (ordering_table[phase_or_depth] & depth_or_tag) |
            ((unsigned long)packet & low_mask);
    }

    return 0;
}

/* Moves a line effect to a linked actor or forward tile, emits radial sprites, and applies a nearby status effect. */
void move_to_linked_object(LinkedTargetEffectBody *ctrl, ObjectPosition *motion, SpriteFrameState *render_data)
{
    ActorRecord *root;
    /* Caster header, then either the linked position or the forward target coordinates. */
    void *source;
    SpriteFrameState *lookup;
    SpriteFrameState *lookup_2;
    ObjectPosition *root_motion;

    ActorRecord *linked_root;
    u8 *slot;
    SVECTOR delta;
    u16 final_x;
    u16 final_y;
    s32 step;
    s32 diff;
    s32 start_coord;
    s32 floor_height;
    u16 cell_x;
    u16 cell_y;
    u16 start_z;
    s32 state;
    u32 elapsed;

    elapsed = (u16)ctrl->timer;
    state = ctrl->spell.phase;
    root = ctrl->spell.caster;
    ctrl->timer = elapsed + 1;
    switch (state) {
    case 0:
        ctrl->timer = 0;
        ctrl->spell.phase++;
        ctrl->angle = ((u16)root->facing >> 9) & 7;
        /* Clear slots[7] through slots[0]. Keep the slot offset (+0x16) on the store. */
        step = sizeof(ctrl->slots) - 1;
        slot = (u8 *)ctrl + step;
        do {
            slot[0x16] = 0;
            step--;
            slot--;
        } while (step >= 0);
        render_data->color.word = 0x00808080;

    case 1:
        source = NODE_HEADER(root);
        if (resolve_record_orientation_or_fallback(((ObjectNodeHeader *)source)->sprite->source,
                                                   ((ObjectNodeHeader *)source)->sprite, &delta, 0) == 0) {
            if (!(((ObjectNodeHeader *)source)->sprite->flags & 0x8000)) {
                break;
            }
        }

        root_motion = ((ObjectNodeHeader *)source)->position;
        motion->x.w.i = root_motion->x.w.i;
        motion->y.w.i = root_motion->y.w.i;
        start_z = root_motion->z.w.i;
        motion->z.w.i = start_z;
        if (!(((ObjectNodeHeader *)source)->sprite->flags & 0x8000)) {
            motion->x.w.i += delta.vx;
            motion->y.w.i += delta.vy;
            motion->z.w.i += delta.vz;
        } else {
            motion->z.w.i = start_z - 64;
        }
        if (!(*ctrl->spell.context & 0x80)) {
            break;
        }

        ctrl->saved = *motion;
        linked_root = root->target;
        if (linked_root != 0) {
            ObjectPosition *linked_position;

            source = NODE_HEADER(linked_root)->position;
            linked_position = source;

            start_coord = motion->x.w.i;
            delta.vx = __builtin_abs(linked_position->x.w.i - start_coord);

            delta.vy = __builtin_abs(linked_position->y.w.i - motion->y.w.i);

            linked_root = root->target;
            start_coord = motion->z.w.i;
            delta.vz = __builtin_abs(linked_root->ground_height - start_coord);

            linked_root = root->target;
            lookup = NODE_HEADER(linked_root)->sprite;
            ctrl->cell_x = lookup->tile_x;
            ctrl->cell_y = lookup->tile_y;

            ctrl->target[0].v = linked_position->x.v;
            ctrl->target[1].v = linked_position->y.v;
            linked_root = root->target;
            diff = (u16)linked_root->ground_height;
            ctrl->target[2].w.frac = 0;
            ctrl->target[2].w.i = diff;

            motion->velocity_x.v = (ctrl->target[0].v - motion->x.v) / 15;
            motion->velocity_y.v = (ctrl->target[1].v - motion->y.v) / 15;
            motion->velocity_z.v = (ctrl->target[2].v - motion->z.v) / 15;
        } else {
            step = 0;
            lookup_2 = ((ObjectNodeHeader *)source)->sprite;
            cell_x = lookup_2->tile_x;
            cell_y = lookup_2->tile_y;
            final_x = cell_x;
            final_y = cell_y;

            do {
                if ((s16)check_layer_offset_height(((s16)cell_x << 6) & 0xFFC0,
                                       ((s16)cell_y << 6) & 0xFFC0,
                                       root->ground_height,
                                       (s16)(ctrl->angle << 9)) != 0) {
                    break;
                }

                {
                    s16 *x_step;
                    s16 *y_step;
                    s32 probe_z;
                    s32 direction;
                    u16 root_z;

                    direction = (s16)ctrl->angle;
                    root_z = (u16)root->ground_height;
                    lookup = &dir_step_x[direction];
                    x_step = lookup;
                    probe_z = (s16)(root_z - 32);
                    y_step = &dir_step_y[direction];
                    floor_height = sample_terrain_surface_height((((s16)cell_x + *x_step) << 6) + 32 & 0xFFE0,
                                                 (((s16)cell_y + *y_step) << 6) + 32 & 0xFFE0,
                                                 probe_z);
                }
                if ((s16)floor_height >= 513) {
                    break;
                }
                if ((s16)(floor_height - (u16)root->ground_height) < -63) {
                    break;
                }

                {
                    s32 direction;

                    direction = (s16)ctrl->angle;
                    step++;
                    cell_x += dir_step_x[direction];
                    cell_y += dir_step_y[direction];
                    final_x = cell_x;
                    final_y = cell_y;
                }
            } while (step < 8);

            {
                Fixed1616 *target;

                source = ctrl->target;
                target = source;

                target[2].v = 0;
                target[1].v = 0;
                target[0].v = 0;
                target[0].w.i = ((final_x << 16) >> 10) + 32;
                target[1].w.i = ((final_y << 16) >> 10) + 32;
                target[2].w.i = -1024;
                target[2].w.i = sample_terrain_surface_height((u16)target[0].w.i,
                                                            (u16)target[1].w.i, -1024);
                if ((s16)target[2].w.i >= 513) {
                    target[2].w.i = motion->z.w.i + 32;
                }
            }

            motion->velocity_x.v = (ctrl->target[0].v - motion->x.v) / 15;
            motion->velocity_y.v = (ctrl->target[1].v - motion->y.v) / 15;
            motion->velocity_z.v = (ctrl->target[2].v - motion->z.v) / 15;
            ctrl->cell_x = final_x;
            ctrl->cell_y = final_y;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case 2:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        project_and_queue_shaded_line(ctrl, render_data);
        if (ctrl->timer < 15) {
            break;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        create_radius_directional_effects(ctrl, motion, 0, &ctrl->slots[0]);
        break;

    case 3:
    {
        u32 effect_tick;

        effect_tick = (u16)ctrl->timer;
        if ((effect_tick & 7) == 0) {
            create_radius_directional_effects(ctrl, motion, (s16)effect_tick >> 3, &ctrl->slots[0]);
        }
    }
        if (ctrl->timer < 24) {
            break;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        break;

    case 4:
        if (ctrl->timer < 36) {
            break;
        }
        apply_status_to_nearby_actors(ctrl->cell_x, ctrl->cell_y, root, ctrl->spell.variant);
        ctrl->timer = 0;
        ctrl->spell.phase++;
        break;

    case 5:
        if (ctrl->active == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_HEADER(ctrl)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }

    default:
        break;
    }

    ctrl->active = 0;
}
